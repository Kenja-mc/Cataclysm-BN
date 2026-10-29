#include "ui_mockup_kit.h"

#include <algorithm>
#include <ranges>
#include <string>

#include "string_formatter.h"
#include "translations.h"

namespace ui_mockup
{

namespace
{

constexpr auto column_width = 40;

auto card( const canvas &area, const int y, const int rows,
           const std::string &title ) -> catacurses::window
{
    const auto w = kit::panel( area, { .at = point( 0, y ), .width = column_width, .height = rows + 2 } );
    kit::frame( w, { .color = pal::border(), .title = title, .title_color = pal::focus() } );
    return w;
}

auto chip( const catacurses::window &w, const point at, const nc_color color,
           const std::string &text ) -> int
{
    return kit::text( w, at, color, text ) + 3;
}

auto need_chip( const catacurses::window &w, const point at, const char *icon,
                const nc_color icon_color, const hud_snapshot::need &n ) -> int
{
    const auto x = kit::text( w, at, icon_color, icon );
    return chip( w, point( x + 1, at.y ), n.fine ? pal::text() : n.color,
                 n.fine ? std::string( _( "ok" ) ) : n.text );
}

} // namespace

auto draw_opus_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto weapon = card( area, 0, 5, _( "WEAPON" ) );
    // The deck shows the item's tile here; a text cell can only offer its map symbol.
    for( auto y = 1; y <= 3; ++y ) {
        kit::text( weapon, point( 2, y ), pal::border(), y == 1 ? "┌─────┐" : y == 3 ? "└─────┘" : "│     │" );
    }
    kit::text( weapon, point( 5, 2 ), s.weapon_color, s.weapon_symbol );
    kit::text( weapon, point( 11, 1 ), pal::title(), s.weapon );
    kit::text( weapon, point( 11, 2 ), pal::accent(), s.gun ? s.ammo : s.style );
    kit::text( weapon, point( 11, 3 ), s.stance_color, s.stance );

    const auto needs = card( area, 8, 5, _( "NEEDS" ) );
    auto x = chip( needs, point( 2, 1 ), s.hp_color, string_format( "%s%d", glyph::hp, s.hp_percent ) );
    chip( needs, point( x, 1 ), s.pain_level > 0 ? pal::danger() : pal::text(),
          string_format( "%s%d", glyph::pain, s.pain_level ) );
    x = need_chip( needs, point( 2, 2 ), glyph::thirst, pal::thirst(), s.thirst );
    need_chip( needs, point( x, 2 ), glyph::hunger, pal::hunger(), s.hunger );
    x = need_chip( needs, point( 2, 3 ), glyph::rest, pal::rest(), s.rest );
    need_chip( needs, point( x, 3 ), glyph::heat_up, pal::heat(), s.heat );
    x = chip( needs, point( 2, 4 ), pal::stamina(),
              string_format( "%s%d", glyph::stamina, s.stamina * 100 / s.stamina_max ) );
    chip( needs, point( x, 4 ), pal::focus(), string_format( "%s%d", glyph::focus, s.focus ) );
    x = kit::text( needs, point( 2, 5 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = kit::text( needs, point( x, 5 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    kit::text( needs, point( x, 5 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );

    auto wounded = s.limbs | std::views::filter( []( const auto & l ) { return !l.wound.empty(); } );
    const auto count = static_cast<int>( std::ranges::distance( wounded ) );
    const auto body = card( area, 16, 5 + std::max( count, 1 ), _( "BODY" ) );
    kit::text( body, point( 2, 1 ), s.hp_color, string_format( "%s %d%%", glyph::hp, s.hp_percent ) );
    auto y = 3;
    if( count == 0 ) {
        kit::text( body, point( 2, y++ ), pal::muted(), _( "no wounds" ) );
    }
    for( const auto &limb : wounded ) {
        kit::text( body, point( 2, y ), pal::text(), limb.name );
        kit::bar( body, {
            .at = point( 10, y ), .width = 10, .value = limb.hp, .max = limb.hp_max, .fill = limb.wound_color
        } );
        kit::text( body, point( 22, y++ ), limb.wound_color, limb.wound );
    }
    x = kit::text( body, point( 2, y + 1 ), pal::muted(), std::string( "⏎ " ) + _( "info" ) );
    kit::text( body, point( x + 4, y + 1 ), pal::muted(), std::string( "⏎ " ) + _( "body" ) );

    const auto ribbon = kit::panel( area, {
        .at = point( column_width + 1, 0 ), .width = area.width - column_width - 1, .height = 4
    } );
    kit::frame( ribbon, { .color = pal::border() } );
    x = kit::text( ribbon, point( 2, 1 ), s.weather_color, s.weather );
    x = kit::text( ribbon, point( x + 4, 1 ), pal::title(), s.date + " " + s.time );
    kit::text( ribbon, point( x + 4, 1 ), pal::text(), std::string( glyph::place ) + " " + s.place );
    x = kit::text( ribbon, point( 2, 2 ), s.light_color, s.light );
    x = kit::text( ribbon, point( x, 2 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    x = kit::text( ribbon, point( x, 2 ), s.wind_color, string_format( _( "wind %s" ), s.wind ) );
    if( s.safe_mode ) {
        x = kit::text( ribbon, point( x, 2 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
        kit::text( ribbon, point( x, 2 ), s.safe_color, string_format( "[%s %s]", glyph::safe, _( "safe" ) ) );
    }
}

} // namespace ui_mockup
