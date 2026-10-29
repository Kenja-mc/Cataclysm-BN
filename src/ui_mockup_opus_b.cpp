#include "ui_mockup_kit.h"

#include <algorithm>
#include <string>
#include <vector>

#include "output.h"
#include "string_formatter.h"
#include "translations.h"

namespace ui_mockup
{

namespace
{

struct segment
{
    std::string text;
    nc_color color = c_light_gray;
};

/// Prints segments left to right with a muted dot between groups; returns the end column.
auto print_groups( const catacurses::window &w, point at,
                   const std::vector<std::vector<segment>> &groups ) -> int
{
    auto x = at.x;
    for( auto g = size_t{ 0 }; g < groups.size(); ++g ) {
        if( g > 0 ) {
            x = kit::text( w, point( x, at.y ), pal::muted(), std::string( " " ) + glyph::dot + " " );
        }
        for( auto i = size_t{ 0 }; i < groups[g].size(); ++i ) {
            if( i > 0 ) {
                x = kit::text( w, point( x, at.y ), pal::text(), " " );
            }
            x = kit::text( w, point( x, at.y ), groups[g][i].color, groups[g][i].text );
        }
    }
    return x;
}

/// "╟─ TITLE ────[K]╢" divider row, drawn on an existing panel row.
auto section_rule( const catacurses::window &w, const int y, const int width,
                   const std::string &title, const std::string &key ) -> void
{
    const auto key_text = "[" + key + "]";
    const auto head = std::string( "─ " ) + title + " ";
    const auto fill = std::max( 0, width - 2 - kit::width( head ) - kit::width( key_text ) );
    kit::text( w, point( 0, y ), pal::border(), "╟" );
    kit::text( w, point( 1, y ), pal::border(), head + std::string( static_cast<size_t>( fill ), '-' ) );
    kit::text( w, point( width - 1 - kit::width( key_text ), y ), pal::muted(), key_text );
    kit::text( w, point( width - 1, y ), pal::border(), "╢" );
}

} // namespace

auto draw_opus_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    // One tall twin-bordered card on the left, split by section rulers; the map keeps the rest.
    const auto card_w = std::clamp( area.width * 23 / 100, 34, 40 );
    const auto card_h = area.height;
    if( card_h < 16 ) {
        return;
    }
    const auto card = kit::panel( area, { .at = point_zero, .width = card_w, .height = card_h } );
    kit::frame( card, { .style = kit::border::twin, .color = pal::border(), .title = "",
                        .title_color = pal::warm(), .right_title = "", .right_color = pal::muted() } );

    // WEATHER: weather + temperature, date + clock, place · light.
    kit::text( card, point( 2, 1 ), s.weather_color, s.weather );
    kit::text( card, point( 2, 2 ), pal::title(), s.date + " " + s.time );
    kit::text( card, point( 2, 3 ), pal::text(),
               std::string( glyph::place ) + " " + s.place + " " + glyph::dot + " " + s.light );

    // STATUS: weapon + ammo · stance, vitals, needs, load.
    const auto stamina = s.stamina * 100 / s.stamina_max;
    section_rule( card, 4, card_w, "STATUS", "S" );
    const auto weapon_x = kit::text( card, point( 2, 5 ), s.weapon_color, glyph::weapon );
    kit::text( card, point( weapon_x + 1, 5 ), pal::title(), s.weapon );
    const auto ammo_x = kit::text( card, point( weapon_x + 2 + kit::width( s.weapon ), 5 ),
                                   pal::accent(), s.ammo );
    kit::text( card, point( ammo_x + 2, 5 ), pal::border(), "│" );
    kit::text( card, point( ammo_x + 4, 5 ), s.stance_color, s.stance );

    print_groups( card, point( 2, 6 ), {
        { { .text = glyph::hp + std::to_string( s.hp_percent ), .color = s.hp_color } },
        { { .text = glyph::stamina + std::to_string( stamina ), .color = pal::stamina() } },
        { { .text = glyph::focus + std::to_string( s.focus ), .color = pal::focus() } },
        { { .text = glyph::pain + std::to_string( s.pain_level ),
            .color = s.pain.fine ? pal::text() : s.pain.color } },
    } );
    print_groups( card, point( 2, 7 ), {
        { { .text = std::string( glyph::thirst ) + ( s.thirst.fine ? std::string( "ok" ) : s.thirst.text ),
            .color = s.thirst.fine ? pal::text() : s.thirst.color } },
        { { .text = std::string( glyph::rest ) + ( s.rest.fine ? std::string( "ok" ) : s.rest.text ),
            .color = s.rest.fine ? pal::text() : s.rest.color } },
        { { .text = std::string( glyph::heat_up ) + ( s.heat.fine ? std::string( "ok" ) : s.heat.text ),
            .color = s.heat.fine ? pal::text() : s.heat.color } },
        { { .text = std::string( glyph::hunger ) + ( s.hunger.fine ? std::string( "ok" ) : s.hunger.text ),
            .color = s.hunger.fine ? pal::text() : s.hunger.color } },
    } );
    print_groups( card, point( 2, 8 ), {
        { { .text = string_format( "%.1f kg", s.weight_kg ), .color = s.weight_color } },
        { { .text = string_format( "%.1f L", s.volume_l ), .color = s.volume_color } },
    } );

    // BODY: wounded limbs first, then the rest; two columns of name + hp bar + wound.
    section_rule( card, 9, card_w, "BODY", "B" );
    const auto name_w = 6;
    const auto bar_w = 6;
    const auto col_w = name_w + bar_w + 3;
    auto shown = std::vector<const hud_snapshot::limb *>();
    for( const auto &limb : s.limbs ) {
        if( !limb.wound.empty() ) {
            shown.push_back( &limb );
        }
    }
    for( const auto &limb : s.limbs ) {
        if( limb.wound.empty() ) {
            shown.push_back( &limb );
        }
    }
    const auto rows = card_h - 11;
    for( auto i = 0; i < rows * 2 && i < static_cast<int>( shown.size() ); ++i ) {
        const auto &limb = *shown[static_cast<size_t>( i )];
        const auto at = point( 2 + ( i % 2 ) * col_w, 10 + i / 2 );
        kit::text( card, at, pal::text(), limb.name );
        kit::bar( card, { .at = point( at.x + name_w, at.y ), .width = bar_w,
                          .value = limb.hp, .max = limb.hp_max,
                          .fill = limb.color, .empty = pal::border() } );
        if( !limb.wound.empty() ) {
            kit::text( card, point( at.x + name_w + bar_w + 1, at.y ), limb.wound_color, limb.wound );
        }
    }
}

} // namespace ui_mockup