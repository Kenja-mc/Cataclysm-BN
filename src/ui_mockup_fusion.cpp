#include "ui_mockup_kit.h"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "action.h"
#include "catacharset.h"
#include "game.h"
#include "input.h"
#include "options.h"
#include "output.h"
#include "string_formatter.h"
#include "translations.h"

namespace ui_mockup
{

namespace
{

constexpr auto column_width = 38;
constexpr auto deck_height = 7;
constexpr auto sidebar_width = 46;

struct card_options {
    rect at;
    std::string name;
    std::string summary = {};
    nc_color summary_color = c_light_gray;
    std::string key = {};
};

/// A rounded card whose title row carries a live summary and its key, so a collapsed
/// card would still say something.
auto card( const canvas &area, const card_options &opts ) -> catacurses::window
{
    const auto w = kit::panel( area, opts.at );
    kit::frame( w, {
        .style = kit::border::rounded, .color = pal::border(), .title = opts.name,
        .title_color = pal::focus(),
        .right_title = opts.key.empty() ? std::string() : "[" + opts.key + "]",
        .right_color = pal::muted()
    } );
    if( !opts.summary.empty() ) {
        kit::text( w, point( 4 + kit::width( opts.name ), 0 ), opts.summary_color, opts.summary + " " );
    }
    return w;
}

auto dot( const catacurses::window &w, const point at ) -> int
{
    return kit::text( w, at, pal::muted(), std::string( " " ) + glyph::dot + " " );
}

/// The first key bound to `act` in the main game, empty when unbound.
auto key_for( const action_id act ) -> std::string
{
    const auto ctxt = input_context( "DEFAULTMODE" );
    if( ctxt.key_bound_to( action_ident( act ), 0, false ).empty() ) {
        return {};
    }
    const auto desc = ctxt.get_desc( action_ident( act ), 1 );
    return desc == inp_mngr.get_keyname( ' ', input_event_t::keyboard ) ? std::string( _( "spc" ) ) : desc;
}

/// The handful of keys a player needs most, with their live bindings.
auto draw_hints( const catacurses::window &w, const point at, const int width ) -> void
{
    struct entry {
        std::vector<action_id> acts;
        const char *label;
    };
    const auto entries = std::array<entry, 9> { {
            { { ACTION_MOVE_FORTH, ACTION_MOVE_LEFT, ACTION_MOVE_BACK, ACTION_MOVE_RIGHT }, translate_marker( "move" ) },
            { { ACTION_EXAMINE }, translate_marker( "interact" ) },
            { { ACTION_INVENTORY }, translate_marker( "inventory" ) },
            { { ACTION_ACTIONMENU }, translate_marker( "menus" ) },
            { { ACTION_FIRE }, translate_marker( "attack" ) },
            { { ACTION_PICKUP }, translate_marker( "pick up" ) },
            { { ACTION_PAUSE }, translate_marker( "wait" ) },
            { { ACTION_MAP }, translate_marker( "map" ) },
            { { ACTION_KEYBINDINGS }, translate_marker( "all keys" ) }
        }
    };
    auto x = at.x;
    for( const auto &e : entries ) {
        auto keys = std::string();
        for( const auto act : e.acts ) {
            keys += key_for( act );
        }
        if( keys.empty() ) {
            continue;
        }
        if( x + kit::width( keys ) + 1 + utf8_width( _( e.label ) ) > at.x + width ) {
            break;
        }
        x = kit::text( w, point( x, at.y ), pal::focus(), keys );
        x = kit::text( w, point( x + 1, at.y ), pal::muted(), _( e.label ) ) + 3;
    }
}

/// One vital: glyph, gauge, number.
auto vital( const catacurses::window &w, const int y, const char *icon, const nc_color color,
            const int value, const int max, const std::string &label ) -> void
{
    kit::text( w, point( 2, y ), color, icon );
    kit::bar( w, { .at = point( 4, y ), .width = 14, .value = value, .max = max, .fill = color } );
    kit::text( w, point( 20, y ), pal::text(), label );
}

auto need( const catacurses::window &w, const point at, const char *icon, const nc_color icon_color,
           const hud_snapshot::need &n ) -> void
{
    const auto x = kit::text( w, at, icon_color, icon );
    kit::text( w, point( x + 1, at.y ), n.fine ? pal::muted() : n.color,
               n.fine ? std::string( _( "ok" ) ) : n.text );
}

auto draw_status( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto w = card( area, {
        .at = { .at = point_zero, .width = column_width, .height = 9 },
        .name = _( "STATUS" ), .summary = s.stance, .summary_color = s.stance_color, .key = "S"
    } );
    vital( w, 1, glyph::hp, s.hp_color, s.hp_percent, 100, string_format( "%d%%", s.hp_percent ) );
    vital( w, 2, glyph::stamina, pal::stamina(), s.stamina, s.stamina_max,
           string_format( "%d%%", s.stamina * 100 / s.stamina_max ) );
    vital( w, 3, glyph::focus, pal::focus(), s.focus, 100, std::to_string( s.focus ) );
    kit::text( w, point( 28, 3 ), s.pain_level > 0 ? pal::danger() : pal::muted(),
               string_format( "%s %d", glyph::pain, s.pain_level ) );
    kit::hline( w, point( 2, 4 ), column_width - 4, pal::border() );
    need( w, point( 2, 5 ), glyph::thirst, pal::thirst(), s.thirst );
    need( w, point( 20, 5 ), glyph::rest, pal::rest(), s.rest );
    need( w, point( 2, 6 ), glyph::hunger, pal::hunger(), s.hunger );
    need( w, point( 20, 6 ), glyph::heat_up, pal::heat(), s.heat );
    auto x = kit::text( w, point( 2, 7 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = dot( w, point( x, 7 ) );
    kit::text( w, point( x, 7 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );
}

auto draw_ribbon( const canvas &area, const hud_snapshot::snapshot &s, const int right ) -> void
{
    const auto w = kit::panel( area, { .at = point( column_width + 1, 0 ), .width = right - column_width - 2, .height = 1 } );
    auto x = kit::text( w, point( 1, 0 ), pal::title(), s.date + " " + s.time );
    x = dot( w, point( x, 0 ) );
    x = kit::text( w, point( x, 0 ), pal::text(), std::string( glyph::place ) + " " + s.place );
    x = dot( w, point( x, 0 ) );
    x = kit::text( w, point( x, 0 ), s.weather_color, s.weather );
    x = dot( w, point( x, 0 ) );
    x = kit::text( w, point( x, 0 ), s.light_color, s.light );
    x = dot( w, point( x, 0 ) );
    x = kit::text( w, point( x, 0 ), s.wind_color, s.wind );
    if( s.safe_mode ) {
        x = dot( w, point( x, 0 ) );
        kit::text( w, point( x, 0 ), s.safe_color, string_format( "%s %s", glyph::safe, _( "safe" ) ) );
    }
}

struct section_options {
    int y = 0;
    std::string name;
    std::string summary = {};
    nc_color summary_color = c_light_gray;
    std::string key = {};
};

/// A classic sidebar section rule: "├─ BODY 2 wounded ────── [B] ─".
auto section( const catacurses::window &w, const section_options &opts ) -> void
{
    const auto width = getmaxx( w );
    kit::hline( w, point( 1, opts.y ), width - 1, pal::border() );
    kit::text( w, point( 0, opts.y ), pal::border(), opts.y == 0 ? "┬" : "├" );
    const auto x = kit::text( w, point( 2, opts.y ), pal::focus(), " " + opts.name + " " );
    if( !opts.summary.empty() ) {
        kit::text( w, point( x, opts.y ), opts.summary_color, opts.summary + " " );
    }
    if( !opts.key.empty() ) {
        kit::text_right( w, opts.y, width - 2, pal::muted(), " [" + opts.key + "] " );
    }
}

auto body_rows( const catacurses::window &w, const int y, const hud_snapshot::snapshot &s ) -> void
{
    for( auto i = 0; i < static_cast<int>( s.limbs.size() ); ++i ) {
        const auto &limb = s.limbs[static_cast<size_t>( i )];
        const auto hurt = !limb.wound.empty() || limb.hp < limb.hp_max;
        kit::text( w, point( 2, y + i ), hurt ? pal::title() : pal::muted(), limb.name );
        kit::bar( w, {
            .at = point( 9, y + i ), .width = 10, .value = limb.hp, .max = limb.hp_max,
            .fill = limb.wound.empty() ? limb.color : limb.wound_color
        } );
        kit::text( w, point( 21, y + i ), limb.wound_color, limb.wound );
    }
}

auto around_rows( const catacurses::window &w, const int y, const hud_snapshot::snapshot &s ) -> void
{
    // Snapshot order is N, NE, E, SE, S, SW, W, NW, near; the grid reads row by row.
    struct cell {
        const char *label;
        size_t index;
    };
    static constexpr auto grid = std::array<cell, 9> { {
            { "NW", 7 }, { "N", 0 }, { "NE", 1 }, { "W", 6 }, { "@", 8 }, { "E", 2 },
            { "SW", 5 }, { "S", 4 }, { "SE", 3 }
        }
    };
    const auto column = ( getmaxx( w ) - 4 ) / 3;
    for( auto i = size_t{ 0 }; i < grid.size(); ++i ) {
        const auto &c = s.compass[grid[i].index];
        const auto at = point( 2 + static_cast<int>( i % 3 ) * column, y + static_cast<int>( i / 3 ) );
        const auto color = c.count == 0 ? pal::muted() : c.dangerous ? pal::danger() : pal::title();
        const auto x = kit::text( w, at, grid[i].index == 8 ? pal::title() : color, grid[i].label );
        if( c.count > 0 ) {
            kit::text( w, point( x + 1, at.y ), color, string_format( "%s%d", c.symbols, c.count ) );
        }
    }
}

auto log_rows( const catacurses::window &w, const int y, const hud_snapshot::snapshot &s ) -> void
{
    const auto rows = getmaxy( w ) - y;
    auto lines = std::vector<std::string>();
    for( const auto &msg : s.log ) {
        const auto folded = foldstring( msg, getmaxx( w ) - 6 );
        for( auto i = size_t{ 0 }; i < folded.size(); ++i ) {
            lines.push_back( ( i == 0 ? std::string( glyph::log ) + " " : std::string( "  " ) ) + folded[i] );
        }
    }
    const auto first = std::max( 0, static_cast<int>( lines.size() ) - rows );
    for( auto i = first; i < static_cast<int>( lines.size() ); ++i ) {
        // Older lines fade so the newest reads first.
        const auto newest = i >= static_cast<int>( lines.size() ) - 2;
        kit::text( w, point( 2, y + i - first ), newest ? pal::title() : pal::text(),
                   lines[static_cast<size_t>( i )] );
    }
}

/// Body, surroundings and log stacked in one full-height column, as the classic sidebar does.
auto draw_sidebar( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto w = kit::panel( area, {
        .at = point( area.width - sidebar_width, 0 ), .width = sidebar_width, .height = area.height
    } );
    kit::vline( w, point_zero, area.height, pal::border() );
    auto y = 0;
#if defined(TILES)
    if( get_option<bool>( "PIXEL_MINIMAP" ) ) {
        section( w, { .y = 0, .name = _( "MAP" ), .summary = s.place, .summary_color = pal::muted() } );
        const auto option_rows = get_option<int>( "PIXEL_MINIMAP_HEIGHT" );
        const auto rows = std::clamp( option_rows > 0 ? option_rows : 12, 6, 16 );
        // The tiles renderer paints the pixel minimap into whichever window the game names.
        g->draw_pixel_minimap( kit::panel( area, {
            .at = point( area.width - sidebar_width + 1, 1 ), .width = sidebar_width - 1, .height = rows
        } ) );
        y = 1 + rows;
    }
#endif
    const auto wounded = std::ranges::count_if( s.limbs, []( const auto & l ) { return !l.wound.empty(); } );
    section( w, {
        .y = y, .name = _( "BODY" ),
        .summary = wounded > 0 ? string_format( _( "%d wounded" ), wounded ) : std::string( _( "no wounds" ) ),
        .summary_color = wounded > 0 ? pal::danger() : pal::muted(), .key = "B"
    } );
    body_rows( w, y + 1, s );
    y += 1 + static_cast<int>( s.limbs.size() );
    auto seen = 0;
    for( const auto &c : s.compass ) {
        seen += c.count;
    }
    section( w, {
        .y = y, .name = _( "AROUND" ),
        .summary = seen > 0 ? string_format( _( "%d seen" ), seen ) : std::string( _( "clear" ) ),
        .summary_color = seen > 0 ? pal::danger() : pal::muted()
    } );
    around_rows( w, y + 1, s );
    y += 4;
    section( w, { .y = y, .name = _( "LOG" ), .key = "L" } );
    log_rows( w, y + 1, s );
}

auto draw_deck( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto top = area.height - deck_height;
    const auto width = area.width - sidebar_width;
    const auto deck = card( area, {
        .at = { .at = point( 0, top ), .width = width, .height = deck_height },
        .name = _( "LOADOUT" ),
        .summary = string_format( "%s kg  %s L", s.weight, s.volume ), .summary_color = pal::muted(), .key = "I"
    } );

    // Weapon card: the item's map symbol stands in for its tile.
    kit::text( deck, point( 2, 1 ), pal::border(), "╭─────╮" );
    kit::text( deck, point( 2, 2 ), pal::border(), "│     │" );
    kit::text( deck, point( 2, 3 ), pal::border(), "╰─────╯" );
    kit::text( deck, point( 5, 2 ), s.weapon_color, s.weapon_symbol );
    kit::text( deck, point( 11, 1 ), pal::title(), utf8_truncate( s.weapon, 28 ) );
    auto x = 11;
    if( s.gun ) {
        x = kit::text( deck, point( x, 2 ), pal::accent(), s.ammo );
        x = dot( deck, point( x, 2 ) );
    }
    kit::text( deck, point( x, 2 ), pal::text(), std::string( glyph::weapon ) + " " + _( "wielded" ) );
    kit::text( deck, point( 11, 3 ), pal::muted(), s.style.empty() ? s.stance : s.style );

    // Quick slots.
    constexpr auto slots = 6;
    constexpr auto slot_x = 42;
    for( auto i = 0; i < slots; ++i ) {
        const auto sx = slot_x + i * 6;
        const auto lit = i == 0;
        const auto color = lit ? pal::accent() : pal::border();
        kit::text( deck, point( sx, 1 ), color, "╭───╮" );
        kit::text( deck, point( sx, 2 ), color, "│   │" );
        kit::text( deck, point( sx, 3 ), color, "╰───╯" );
        kit::text( deck, point( sx + 1, 2 ), lit ? pal::accent() : pal::muted(), std::to_string( i + 1 ) );
        if( static_cast<size_t>( i ) < s.loadout.size() ) {
            const auto &item = s.loadout[static_cast<size_t>( i )];
            kit::text( deck, point( sx + 3, 2 ), item.color, item.symbol );
        }
    }

    // Character readings the old Stats and Movement windows carried.
    const auto info_x = slot_x + slots * 6 + 4;
    kit::vline( deck, point( info_x - 2, 1 ), 3, pal::border() );
    auto ix = kit::text( deck, point( info_x, 1 ), pal::muted(), _( "Str " ) );
    ix = kit::text( deck, point( ix, 1 ), pal::title(), std::to_string( s.str ) );
    ix = kit::text( deck, point( ix + 2, 1 ), pal::muted(), _( "Dex " ) );
    ix = kit::text( deck, point( ix, 1 ), pal::title(), std::to_string( s.dex ) );
    ix = kit::text( deck, point( ix + 2, 1 ), pal::muted(), _( "Int " ) );
    ix = kit::text( deck, point( ix, 1 ), pal::title(), std::to_string( s.intel ) );
    ix = kit::text( deck, point( ix + 2, 1 ), pal::muted(), _( "Per " ) );
    kit::text( deck, point( ix, 1 ), pal::title(), std::to_string( s.per ) );
    ix = kit::text( deck, point( info_x, 2 ), pal::muted(), _( "Speed " ) );
    ix = kit::text( deck, point( ix, 2 ), pal::title(), std::to_string( s.speed ) );
    ix = kit::text( deck, point( ix + 2, 2 ), pal::muted(), _( "Move " ) );
    kit::text( deck, point( ix, 2 ), pal::title(), std::to_string( s.move_counter ) );
    ix = kit::text( deck, point( info_x, 3 ), pal::muted(), _( "Sound " ) );
    ix = kit::text( deck, point( ix, 3 ), pal::title(), s.sound );
    ix = kit::text( deck, point( ix + 2, 3 ), pal::muted(), _( "Mood " ) );
    kit::text( deck, point( ix, 3 ), pal::title(), std::to_string( s.morale ) );

    kit::hline( deck, point( 2, 4 ), width - 4, pal::border() );
    draw_hints( deck, point( 2, 5 ), width - 4 );
}

} // namespace

auto draw_fusion( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    draw_status( area, s );
    draw_ribbon( area, s, area.width - sidebar_width );
    draw_sidebar( area, s );
    draw_deck( area, s );
}

} // namespace ui_mockup
