#include "ui_mockup_kit.h"

#include <algorithm>
#include <string>
#include <vector>

#include "catacharset.h"
#include "output.h"
#include "string_formatter.h"
#include "translations.h"

namespace ui_mockup
{

namespace
{

auto mood_text( const int morale ) -> std::string
{
    if( morale > 20 ) {
        return ":)";
    }
    if( morale > 0 ) {
        return ":|";
    }
    if( morale == 0 ) {
        return ":|";
    }
    if( morale > -20 ) {
        return ":(";
    }
    return ":'(";
}

auto draw_section_rule( const catacurses::window &w, const int y, const int width,
                        const std::string &label ) -> void
{
    kit::hline( w, point( 1, y ), width - 2, pal::border(), "\u2500" );
    kit::text( w, point( 2, y ), pal::accent(), string_format( " %s ", label ) );
}

auto need_label( const char *icon, const hud_snapshot::need &n ) -> std::string
{
    const auto val = n.fine ? std::string( _( "ok" ) ) : n.text;
    return string_format( "%s %s", icon, val );
}

/// Trims `s` to `max_w` cells, marking the cut with an ellipsis.
auto clip_text( const std::string &s, const int max_w ) -> std::string
{
    if( kit::width( s ) <= max_w ) {
        return s;
    }
    auto out = std::string();
    auto used = 0;
    for( const auto ch : utf8_display_split( s ) ) {
        const auto cw = kit::width( ch );
        if( used + cw > max_w - 1 ) {
            out += "\u2026";
            break;
        }
        out += ch;
        used += cw;
    }
    return out;
}

} // namespace

auto draw_m11a_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto rail_w = 24;
    const auto map_w = area.width - rail_w;
    const auto log_h = 5;
    const auto map_h = area.height - log_h;

    const auto twin_frame = kit::frame_options{
        .style = kit::border::twin, .color = pal::border(),
        .title = {}, .title_color = c_light_gray, .right_title = {}, .right_color = c_dark_gray
    };
    const auto sharp_frame = kit::frame_options{
        .style = kit::border::sharp, .color = pal::border(),
        .title = {}, .title_color = c_light_gray, .right_title = {}, .right_color = c_dark_gray
    };

    const auto stamina = s.stamina_max > 0 ? s.stamina * 100 / s.stamina_max : 0;

    const auto rail = kit::panel( area, { .at = point( map_w, 0 ), .width = rail_w, .height = map_h } );
    kit::frame( rail, twin_frame );

    auto y = 1;
    kit::text( rail, point( 2, y ), s.hp_color, string_format( "%s%d", glyph::hp, s.hp_percent ) );
    kit::text( rail, point( 8, y ), pal::stamina(), string_format( "%s%d", glyph::stamina, stamina ) );
    kit::text( rail, point( 14, y ), pal::focus(), string_format( "%s%d", glyph::focus, s.focus ) );
    ++y;
    kit::text( rail, point( 2, y ), s.pain.fine ? pal::text() : s.pain.color,
               string_format( "%s%d", glyph::pain, s.pain_level ) );
    ++y;

    draw_section_rule( rail, y, rail_w, _( "NEEDS" ) );
    ++y;
    kit::text( rail, point( 2, y ), s.thirst.fine ? pal::text() : s.thirst.color,
               need_label( glyph::thirst, s.thirst ) );
    ++y;
    const auto hunger_s = need_label( glyph::hunger, s.hunger );
    const auto rest_s = need_label( glyph::rest, s.rest );
    kit::text( rail, point( 2, y ), s.hunger.fine ? pal::text() : s.hunger.color, hunger_s );
    kit::text( rail, point( 2 + kit::width( hunger_s ) + 1, y ), s.rest.fine ? pal::text() : s.rest.color, rest_s );
    ++y;
    kit::text( rail, point( 2, y ), s.heat.fine ? pal::text() : s.heat.color,
               need_label( glyph::heat_up, s.heat ) );
    ++y;

    draw_section_rule( rail, y, rail_w, _( "ENVIRONMENT" ) );
    ++y;
    kit::text( rail, point( 2, y ), pal::text(),
               string_format( "%s %s", glyph::place, clip_text( s.place, rail_w - 6 ) ) );
    ++y;
    kit::text( rail, point( 2, y ), s.weather_color, s.weather );
    kit::text( rail, point( 2 + kit::width( s.weather ) + 1, y ), pal::muted(), glyph::dot );
    kit::text( rail, point( 2 + kit::width( s.weather ) + 3, y ), s.light_color, s.light );
    ++y;

    draw_section_rule( rail, y, rail_w, _( "LOAD" ) );
    ++y;
    kit::text( rail, point( 2, y ), s.weight_color,
               string_format( "%.1f kg", s.weight_kg ) );
    kit::text( rail, point( 2 + kit::width( string_format( "%.1f kg", s.weight_kg ) ) + 1, y ),
               pal::muted(), glyph::dot );
    const auto vol_s = string_format( "%.1f L", s.volume_l );
    kit::text( rail, point( 2 + kit::width( string_format( "%.1f kg", s.weight_kg ) ) + 3, y ),
               s.volume_color, vol_s );
    ++y;

    draw_section_rule( rail, y, rail_w, _( "TURN" ) );
    ++y;
    kit::text( rail, point( 2, y ), pal::text(),
               string_format( "move %d %s speed %d", s.move_counter, glyph::dot, s.speed ) );
    ++y;
    kit::text( rail, point( 2, y ), pal::text(),
               string_format( "sound %s %s mood %s", s.sound, glyph::dot, mood_text( s.morale ) ) );
    ++y;

    draw_section_rule( rail, y, rail_w, _( "WIELD" ) );
    ++y;
    kit::text( rail, point( 2, y ), s.weapon_color, glyph::weapon );
    const auto wpn_name = clip_text( s.weapon, rail_w - 10 );
    kit::text( rail, point( 4, y ), pal::title(), wpn_name );
    if( !s.ammo.empty() ) {
        kit::text_right( rail, y, rail_w - 2, pal::accent(), s.ammo );
    }

    const auto log = kit::panel( area, { .at = point( 0, map_h ), .width = area.width, .height = log_h } );
    kit::frame( log, sharp_frame );

    const auto inner_w = area.width - 4;
    auto lines = std::vector<std::string>();
    for( const auto &msg : s.log ) {
        lines.push_back( msg );
    }
    const auto first = std::max( 0, static_cast<int>( lines.size() ) - 3 );
    for( auto i = 0; i < 3 && first + i < static_cast<int>( lines.size() ); ++i ) {
        const auto line = string_format( "%s %s", glyph::log, lines[static_cast<size_t>( first + i )] );
        kit::text( log, point( 2, 1 + i ), pal::text(), clip_text( line, inner_w ) );
    }

    const auto hints = std::string( "[i]nv [c]raft [m]ap [Tab] stats [Esc]" );
    kit::text_right( log, 3, area.width - 2, pal::muted(), hints );
}

auto draw_m11a_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto band_h = 4;
    const auto map_y = band_h;
    const auto map_h = area.height - band_h * 2;

    const auto twin_frame = kit::frame_options{
        .style = kit::border::twin, .color = pal::border(),
        .title = {}, .title_color = c_light_gray, .right_title = {}, .right_color = c_dark_gray
    };
    const auto sharp_frame = kit::frame_options{
        .style = kit::border::sharp, .color = pal::border(),
        .title = {}, .title_color = c_light_gray, .right_title = {}, .right_color = c_dark_gray
    };

    const auto stamina = s.stamina_max > 0 ? s.stamina * 100 / s.stamina_max : 0;

    const auto top = kit::panel( area, { .at = point_zero, .width = area.width, .height = band_h } );
    kit::frame( top, twin_frame );

    auto x = 2;
    x = kit::text( top, point( x, 1 ), s.hp_color, string_format( "%s%d", glyph::hp, s.hp_percent ) );
    x = kit::text( top, point( x + 1, 1 ), pal::stamina(), string_format( "%s%d", glyph::stamina, stamina ) );
    x = kit::text( top, point( x + 1, 1 ), pal::focus(), string_format( "%s%d", glyph::focus, s.focus ) );
    x = kit::text( top, point( x + 1, 1 ), s.pain.fine ? pal::text() : s.pain.color,
                   string_format( "%s%d", glyph::pain, s.pain_level ) );
    x = kit::text( top, point( x + 2, 1 ), pal::title(), string_format( "%s %s", s.date, s.time ) );
    x = kit::text( top, point( x + 2, 1 ), pal::text(), glyph::place );
    x = kit::text( top, point( x, 1 ), pal::text(), clip_text( s.place, 20 ) );
    x = kit::text( top, point( x + 1, 1 ), pal::muted(), glyph::dot );
    x = kit::text( top, point( x, 1 ), s.weather_color, s.weather );
    x = kit::text( top, point( x + 1, 1 ), pal::muted(), glyph::dot );
    x = kit::text( top, point( x, 1 ), s.light_color, s.light );
    if( s.safe_mode ) {
        const auto safe_s = string_format( "[%s %s]", glyph::safe, _( "safe" ) );
        kit::text_right( top, 1, area.width - 2, s.safe_color, safe_s );
    }

    x = 2;
    x = kit::text( top, point( x, 2 ), s.thirst.fine ? pal::text() : s.thirst.color,
                   need_label( glyph::thirst, s.thirst ) );
    x = kit::text( top, point( x + 1, 2 ), s.hunger.fine ? pal::text() : s.hunger.color,
                   need_label( glyph::hunger, s.hunger ) );
    x = kit::text( top, point( x + 1, 2 ), s.rest.fine ? pal::text() : s.rest.color,
                   need_label( glyph::rest, s.rest ) );
    x = kit::text( top, point( x + 1, 2 ), s.heat.fine ? pal::text() : s.heat.color,
                   need_label( glyph::heat_up, s.heat ) );
    x = kit::text( top, point( x + 2, 2 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = kit::text( top, point( x, 2 ), pal::muted(), glyph::dot );
    kit::text( top, point( x + 1, 2 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );

    const auto map = kit::panel( area, { .at = point( 0, map_y ), .width = area.width, .height = map_h } );
    kit::frame( map, sharp_frame );

    const auto bot = kit::panel( area, { .at = point( 0, area.height - band_h ), .width = area.width, .height = band_h } );
    kit::frame( bot, twin_frame );

    x = 2;
    x = kit::text( bot, point( x, 1 ), s.weapon_color, glyph::weapon );
    x = kit::text( bot, point( x, 1 ), pal::title(), clip_text( s.weapon, 20 ) );
    if( !s.ammo.empty() ) {
        x = kit::text( bot, point( x + 1, 1 ), pal::accent(), s.ammo );
    }
    x = kit::text( bot, point( x + 1, 1 ), pal::border(), "│" );
    x = kit::text( bot, point( x + 1, 1 ), s.stance_color, s.stance );
    x = kit::text( bot, point( x + 1, 1 ), pal::border(), "│" );
    x = kit::text( bot, point( x + 1, 1 ), pal::hp(), string_format( "%sbody", glyph::hp ) );
    x = kit::text( bot, point( x, 1 ), pal::text(), " " );
    kit::bar( bot, { .at = point( x, 1 ), .width = 4, .value = s.hp_percent, .max = 100,
                     .fill = s.hp_color, .empty = pal::border()
                   } );
    x += 4;
    x = kit::text( bot, point( x + 1, 1 ), pal::border(), "│" );
    x = kit::text( bot, point( x + 1, 1 ), pal::text(), glyph::log );
    x = kit::text( bot, point( x, 1 ), pal::text(), " " );
    if( !s.log.empty() ) {
        const auto latest = s.log.back();
        kit::text( bot, point( x, 1 ), pal::text(), clip_text( latest, area.width - x - 3 ) );
    }
}

auto draw_m11a_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto top_h = 3;
    const auto bot_h = 4;
    const auto map_y = top_h;
    const auto map_h = area.height - top_h - bot_h;

    const auto twin_frame = kit::frame_options{
        .style = kit::border::twin, .color = pal::border(),
        .title = {}, .title_color = c_light_gray, .right_title = {}, .right_color = c_dark_gray
    };
    const auto sharp_frame = kit::frame_options{
        .style = kit::border::sharp, .color = pal::border(),
        .title = {}, .title_color = c_light_gray, .right_title = {}, .right_color = c_dark_gray
    };

    const auto stamina = s.stamina_max > 0 ? s.stamina * 100 / s.stamina_max : 0;

    const auto top = kit::panel( area, { .at = point_zero, .width = area.width, .height = top_h } );
    kit::frame( top, twin_frame );

    auto x = 2;
    x = kit::text( top, point( x, 1 ), s.hp_color, string_format( "%s%d", glyph::hp, s.hp_percent ) );
    x = kit::text( top, point( x + 1, 1 ), pal::stamina(), glyph::stamina );
    kit::bar( top, { .at = point( x, 1 ), .width = 2, .value = stamina, .max = 100,
                     .fill = pal::stamina(), .empty = pal::border(), .ascii = true
                   } );
    x += 2;
    x = kit::text( top, point( x + 1, 1 ), pal::focus(), string_format( "%s%d", glyph::focus, s.focus ) );
    x = kit::text( top, point( x + 1, 1 ), s.pain.fine ? pal::text() : s.pain.color,
                   string_format( "%s%d", glyph::pain, s.pain_level ) );
    x = kit::text( top, point( x + 1, 1 ), s.thirst.fine ? pal::text() : s.thirst.color,
                   need_label( glyph::thirst, s.thirst ) );
    x = kit::text( top, point( x + 1, 1 ), s.hunger.fine ? pal::text() : s.hunger.color,
                   need_label( glyph::hunger, s.hunger ) );
    x = kit::text( top, point( x + 1, 1 ), s.rest.fine ? pal::text() : s.rest.color,
                   need_label( glyph::rest, s.rest ) );
    x = kit::text( top, point( x + 1, 1 ), s.heat.fine ? pal::text() : s.heat.color,
                   need_label( glyph::heat_up, s.heat ) );
    x = kit::text( top, point( x + 2, 1 ), pal::title(), string_format( "%s %s", s.date, s.time ) );
    x = kit::text( top, point( x + 1, 1 ), s.weight_color, string_format( "%.1fkg", s.weight_kg ) );
    x = kit::text( top, point( x + 1, 1 ), s.volume_color, string_format( "%.1fL", s.volume_l ) );
    if( s.safe_mode ) {
        const auto safe_s = string_format( "[%s]", glyph::safe );
        kit::text_right( top, 1, area.width - 2, s.safe_color, safe_s );
    }

    const auto map = kit::panel( area, { .at = point( 0, map_y ), .width = area.width, .height = map_h } );
    kit::frame( map, sharp_frame );

    const auto bot = kit::panel( area, { .at = point( 0, area.height - bot_h ), .width = area.width, .height = bot_h } );

    auto lines = std::vector<std::string>();
    for( const auto &msg : s.log ) {
        lines.push_back( msg );
    }
    const auto log_count = std::min( 2, static_cast<int>( lines.size() ) );
    const auto first = std::max( 0, static_cast<int>( lines.size() ) - log_count );
    for( auto i = 0; i < log_count; ++i ) {
        const auto line = string_format( "%s %s", glyph::log, lines[static_cast<size_t>( first + i )] );
        kit::text( bot, point( 1, i ), pal::text(), clip_text( line, area.width - 2 ) );
    }

    const auto hint1 = std::string( "[i]nv [f]ire [r]eload [g]rab [e]at · " ) +
                       string_format( "%s%s · %s · %.1fkg", glyph::place, s.place, s.light, s.weight_kg );
    kit::text( bot, point( 1, 2 ), pal::muted(), clip_text( hint1, area.width - 2 ) );

    const auto hint2 = std::string( "[Tab] map · [Tab] full vitals (body, volume, heat)" );
    kit::text( bot, point( 1, 3 ), pal::muted(), clip_text( hint2, area.width - 2 ) );
}

} // namespace ui_mockup