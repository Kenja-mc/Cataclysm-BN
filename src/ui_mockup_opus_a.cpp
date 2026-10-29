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

struct segment {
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
            x = kit::text( w, point( x, at.y ), pal::muted(), std::string( "  " ) + glyph::dot + "  " );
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

auto need_segment( const char *icon, const nc_color icon_color,
                   const hud_snapshot::need &n ) -> std::vector<segment>
{
    return {
        { .text = icon, .color = icon_color },
        { .text = n.fine ? std::string( _( "ok" ) ) : n.text, .color = n.fine ? pal::text() : n.color }
    };
}

auto draw_compass( const catacurses::window &w, const point at,
                   const hud_snapshot::snapshot &s ) -> void
{
    // Snapshot order is N, NE, E, SE, S, SW, W, NW, near; the grid is read row by row.
    struct cell {
        const char *label;
        int index;
    };
    static constexpr auto grid = std::array<cell, 9> { {
            { "NW", 7 }, { "N", 0 }, { "NE", 1 },
            { "W", 6 }, { "@", 8 }, { "E", 2 },
            { "SW", 5 }, { "S", 4 }, { "SE", 3 }
        }
    };
    for( auto i = size_t{ 0 }; i < grid.size(); ++i ) {
        const auto &c = s.compass[static_cast<size_t>( grid[i].index )];
        const auto pos = at + point( static_cast<int>( i % 3 ) * 9, static_cast<int>( i / 3 ) );
        const auto color = c.count == 0 ? pal::muted() : c.dangerous ? pal::danger() : pal::title();
        auto x = kit::text( w, pos, grid[i].index == 8 ? pal::title() : color, grid[i].label );
        if( c.count > 0 ) {
            kit::text( w, point( x + 1, pos.y ), color, string_format( "%s%d", c.symbols, c.count ) );
        }
    }
}

} // namespace

auto draw_opus_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto frame = kit::frame_options{ .color = pal::border() };

    const auto top = kit::panel( area, { .at = point_zero, .width = area.width, .height = 3 } );
    kit::frame( top, frame );
    const auto end = print_groups( top, point( 2, 1 ), {
        { { .text = s.weather, .color = s.weather_color } },
        { { .text = s.date + " " + s.time, .color = pal::title() } },
        { { .text = glyph::place, .color = pal::text() }, { .text = s.place, .color = pal::text() } },
        { { .text = s.light, .color = s.light_color } },
        { { .text = string_format( _( "wind %s" ), s.wind ), .color = s.wind_color } },
    } );
    if( s.safe_mode ) {
        const auto safe = std::string( glyph::safe ) + " " + _( "safe" );
        if( end + kit::width( safe ) + 4 < area.width ) {
            kit::text_right( top, 1, area.width - 2, s.safe_color, safe );
        }
    }

    const auto status = kit::panel( area, { .at = point( 0, 3 ), .width = area.width, .height = 3 } );
    kit::frame( status, frame );
    const auto stamina = s.stamina * 100 / s.stamina_max;
    print_groups( status, point( 2, 1 ), {
        {
            { .text = glyph::weapon, .color = s.weapon_color },
            { .text = s.weapon, .color = pal::title() },
            { .text = s.ammo, .color = pal::accent() }
        },
        { { .text = s.stance, .color = s.stance_color } },
        {
            { .text = string_format( "%s%d", glyph::hp, s.hp_percent ), .color = s.hp_color },
            { .text = string_format( "%s%d", glyph::stamina, stamina ), .color = pal::stamina() },
            { .text = string_format( "%s%d", glyph::focus, s.focus ), .color = pal::focus() },
            { .text = string_format( "%s%d", glyph::pain, s.pain_level ), .color = s.pain.fine ? pal::text() : s.pain.color }
        },
        [&] {
            auto out = need_segment( glyph::thirst, pal::thirst(), s.thirst );
            for( auto part : {
                     need_segment( glyph::hunger, pal::hunger(), s.hunger ),
                     need_segment( glyph::rest, pal::rest(), s.rest ),
                     need_segment( glyph::heat_up, pal::heat(), s.heat )
                 } ) {
                out.insert( out.end(), part.begin(), part.end() );
            }
            return out;
        }(),
        {
            { .text = string_format( "%.1f kg", s.weight_kg ), .color = s.weight_color },
            { .text = glyph::dot, .color = pal::muted() },
            { .text = string_format( "%.1f L", s.volume_l ), .color = s.volume_color }
        },
    } );

    const auto log_width = std::clamp( area.width * 28 / 100, 30, 48 );
    const auto log_height = area.height - 6;
    if( log_height < 8 ) {
        return;
    }
    const auto log = kit::panel( area, {
        .at = point( area.width - log_width, 6 ), .width = log_width, .height = log_height
    } );
    kit::frame( log, { .color = pal::border(), .title = _( "LOG" ), .title_color = pal::focus() } );
    const auto inner = log_width - 4;
    const auto compass_rows = 4;
    const auto rows = log_height - 2 - compass_rows - 1;
    auto lines = std::vector<std::string>();
    for( const auto &msg : s.log ) {
        auto folded = foldstring( msg, inner - 2 );
        for( auto i = size_t{ 0 }; i < folded.size(); ++i ) {
            lines.push_back( ( i == 0 ? std::string( glyph::log ) + " " : std::string( "  " ) ) + folded[i] );
        }
    }
    const auto first = std::max( 0, static_cast<int>( lines.size() ) - rows );
    for( auto i = first; i < static_cast<int>( lines.size() ); ++i ) {
        kit::text( log, point( 2, 1 + i - first ), pal::text(), lines[static_cast<size_t>( i )] );
    }
    kit::hline( log, point( 2, log_height - compass_rows - 1 ), inner, pal::border() );
    draw_compass( log, point( 2, log_height - compass_rows ), s );
}

} // namespace ui_mockup
