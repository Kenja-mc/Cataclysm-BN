#if defined(TILES)
#include "cata_tiles.h"

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <tuple>

#include "avatar.h"
#include "game.h"
#include "icon_font.h"
#include "item.h"
#include "itype.h"
#include "map/map.h"
#include "map/mapdata.h"
#include "map/submap.h"
#include "map_overlay.h"
#include "output.h"
#include "sdl/sdl_wrappers.h"
#include "sdl_utils.h"
#include "sdltiles.h"
#include "vehicle/vehicle.h"
#include "vehicle/vehicle_part.h"
#include "vehicle/vpart_position.h"

namespace
{

const auto empty_string = std::string{};

}

auto cata_tiles::refresh_known_locked_door( const tripoint_bub_ms &p ) -> locked_door_kind
{
    auto &here = get_map();
    auto &you = get_avatar();
    const auto abs = bub_to_abs( p );
    switch( you.get_known_locked_door( abs ) ) {
        case locked_door_kind::none:
            return locked_door_kind::none;
        case locked_door_kind::terrain:
            if( !here.has_flag( "LOCKED", p ) ) {
                you.forget_locked_door( abs );
                return locked_door_kind::none;
            }
            return locked_door_kind::terrain;
        case locked_door_kind::vehicle: {
            const auto vp = here.veh_at( p );
            if( !vp ) {
                you.forget_locked_door( abs );
                return locked_door_kind::none;
            }
            const auto openable = vp->part_with_feature( "OPENABLE", true );
            const auto lock_part = vp->part_with_feature( "DOOR_LOCKING", true );
            if( !openable || !lock_part || !lock_part->part().enabled ||
                vp->vehicle().is_open( openable->part_index() ) ) {
                you.forget_locked_door( abs );
                return locked_door_kind::none;
            }
            return locked_door_kind::vehicle;
        }
    }
    return locked_door_kind::none;
}

auto cata_tiles::draw_known_locked_door( const tripoint_bub_ms &p, const locked_door_kind kind,
        std::multimap<point, formatted_text> &overlay_strings ) -> void
{
    if( kind == locked_door_kind::none ) {
        return;
    }

    if( tileset_ptr && tileset_ptr->find_tile_type( "lock" ) ) {
        const auto lock_tile_id = std::string( "lock" );
        const auto tile = tile_search_params{ .id = lock_tile_id, .category = C_ITEM,
                                              .subcategory = empty_string, .subtile = 0, .rota = 0 };
        auto height_3d = 0;
        if( draw_from_id_string( tile, p, std::nullopt, std::nullopt, lit_level::LIT,
                                 false, 0, false, height_3d ) ) {
            return;
        }
    }

    overlay_strings.emplace(
                       player_to_screen( p.xy() ) + point( tile_width / 4, tile_height / 4 ),
                       formatted_text( icon_font::lock, catacurses::yellow, direction::NORTH ) );
}

auto cata_tiles::draw_top_item( const top_item_draw &params ) -> bool
{
    const auto &p = params.pos;
    auto &height_3d = params.height_3d;
    const auto &invisible = params.invisible;
    auto &here = get_map();
    const auto it_override = item_override.find( p );
    const auto overridden = it_override != item_override.end();
    auto itm = static_cast<const item *>( nullptr );
    auto it_id = itype_id{};
    auto mon_id = mtype_id{};
    auto hilite = false;
    if( overridden ) {
        std::tie( it_id, mon_id, hilite ) = it_override->second;
        if( it_id.is_null() ) {
            return false;
        }
    } else if( !invisible[0] && here.sees_some_items( p, g->u ) ) {
        const auto &tile = here.maptile_at( p );
        itm = &tile.get_uppermost_item();
        if( !itm->type ) {
            return false;
        }
        hilite = tile.get_item_count() > 1;
    } else {
        return false;
    }

    auto variant = std::string{};
    const auto &sprite_id = itm ? item_sprite_id( *itm, variant ) : sprite_id_for_type( it_id, mon_id );
    const auto *type = itm ? itm->type : &*it_id;
    const auto category = type->get_item_type_string();
    auto bg_tint = tint_config{};
    auto fg_tint = tint_config{};
    if( itm ) {
        std::tie( bg_tint, fg_tint ) = get_item_color( *itm, here, p );
    }

    const auto lit = overridden ? lit_level::LIT : params.ll;
    const auto tile = tile_search_params{
        .id = sprite_id, .category = C_ITEM, .subcategory = category, .subtile = 0, .rota = 0
    };
    auto drawn = false;
    if( params.surface ) {
        constexpr auto surface_offset = 1;
        auto surface_height = height_3d + surface_offset;
        drawn = draw_from_id_string( tile, p, bg_tint, fg_tint, lit, !overridden, params.z_drop, false,
                                     surface_height );
        height_3d = surface_height - surface_offset;
    } else {
        drawn = draw_from_id_string( tile, p, bg_tint, fg_tint, lit, !overridden, params.z_drop, false,
                                     height_3d );
    }
    if( drawn && hilite ) {
        draw_item_highlight( p );
    }
    return drawn;
}

auto cata_tiles::item_thumbnail_sprite( const item &itm ) -> std::optional<int>
{
    if( !itm.type ) {
        return std::nullopt;
    }
    auto variant = std::string{};
    const auto &sprite_id = item_sprite_id( itm, variant );
    const auto category = itm.type->get_item_type_string();
    const auto tile_params = tile_search_params{
        .id = sprite_id, .category = C_ITEM, .subcategory = category, .subtile = 0, .rota = 0
    };
    const auto search_result = tile_type_search( tile_params );
    if( !search_result ) {
        return std::nullopt;
    }
    const auto picked = search_result->tt->sprite.fg.pick( 0 );
    if( !picked || picked->empty() ) {
        return std::nullopt;
    }
    return picked->front();
}

auto cata_tiles::draw_item_thumbnail( const int tile_idx, const SDL_Rect dest ) -> void
{
    const auto [sprite_tex, warp_offset] = tileset_ptr->get_or_default(
            tile_idx, TILESET_NO_MASK, tileset_fx_type::none, TILESET_NO_COLOR, TILESET_NO_WARP, point_zero );
    if( !sprite_tex ) {
        return;
    }
    auto dst_rect = SDL_FRect{
        .x = static_cast<float>( dest.x ), .y = static_cast<float>( dest.y ),
        .w = static_cast<float>( dest.w ), .h = static_cast<float>( dest.h )
    };
    sprite_tex->render_copy( renderer, &dst_rect );
}

void cata_tiles::draw_health_bar( const map_overlay::overlay &bar )
{
    const auto bar_color = get_hp_bar( bar.value, bar.max_value, true ).second;

    const auto screen = player_to_screen( bar.pos.xy() );
    const auto bar_width = tile_iso ? tile_width * 3 / 4 : tile_width;
    const auto bar_left = screen.x + ( tile_width - bar_width ) / 2;
    const auto bar_height = std::max( 2, tile_height / 16 );
    const auto bar_top = screen.y + tile_height - bar_height - std::max( 1, tile_height / 16 );
    const auto filled = std::clamp<int>( static_cast<int>( bar_width * static_cast<float>(
            bar.value ) / static_cast<float>( bar.max_value ) ), 1, bar_width );

    geometry->rect( renderer, point( bar_left, bar_top ), bar_width, bar_height,
                    SDL_Color{ 0, 0, 0, 255 } );
    geometry->rect( renderer, point( bar_left, bar_top ), filled, bar_height,
                    curses_color_to_SDL( bar_color ) );
}

#endif
