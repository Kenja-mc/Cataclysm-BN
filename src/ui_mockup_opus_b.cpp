#include "ui_mockup_kit.h"

#include <algorithm>
#include <string>

#include "string_formatter.h"
#include "translations.h"

namespace ui_mockup
{

namespace
{

constexpr auto card_width = 40;

auto card( const canvas &area, const int y, const int rows, const std::string &title,
           const std::string &key ) -> catacurses::window
{
    const auto w = kit::panel( area, { .at = point( 0, y ), .width = card_width, .height = rows + 2 } );
    kit::frame( w, {
        .color = pal::border(), .title = title, .title_color = pal::focus(),
        .right_title = "[" + key + "]", .right_color = pal::focus()
    } );
    return w;
}

/// Glyph, then the need's word, or "ok" in plain text when nothing is needed.
auto need( const catacurses::window &w, const point at, const char *icon, const nc_color icon_color,
           const hud_snapshot::need &n ) -> int
{
    const auto x = kit::text( w, at, icon_color, icon );
    return kit::text( w, point( x + 1, at.y ), n.fine ? pal::text() : n.color,
                      n.fine ? std::string( _( "ok" ) ) : n.text ) + 2;
}

} // namespace

auto draw_opus_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto weather = card( area, 0, 3, _( "WEATHER" ), "W" );
    kit::text( weather, point( 2, 1 ), s.weather_color, s.weather );
    kit::text( weather, point( 2, 2 ), pal::title(), s.date + " " + s.time );
    auto x = kit::text( weather, point( 2, 3 ), pal::text(), std::string( glyph::place ) + " " + s.place );
    x = kit::text( weather, point( x, 3 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    kit::text( weather, point( x, 3 ), s.light_color, s.light );

    const auto status = card( area, 6, 5, _( "STATUS" ), "S" );
    x = kit::text( status, point( 2, 1 ), s.weapon_color, glyph::weapon );
    x = kit::text( status, point( x + 1, 1 ), pal::title(), s.weapon );
    kit::text( status, point( x + 2, 1 ), pal::accent(), s.ammo );
    const auto stamina = s.stamina * 100 / s.stamina_max;
    x = kit::text( status, point( 2, 2 ), s.hp_color, string_format( "%s %d", glyph::hp, s.hp_percent ) );
    x = kit::text( status, point( x + 3, 2 ), pal::stamina(), string_format( "%s %d", glyph::stamina, stamina ) );
    x = kit::text( status, point( x + 3, 2 ), pal::focus(), string_format( "%s %d", glyph::focus, s.focus ) );
    kit::text( status, point( x + 3, 2 ), s.pain_level > 0 ? pal::danger() : pal::text(),
               string_format( "%s %d", glyph::pain, s.pain_level ) );
    x = need( status, point( 2, 3 ), glyph::thirst, pal::thirst(), s.thirst );
    x = need( status, point( x, 3 ), glyph::hunger, pal::hunger(), s.hunger );
    x = need( status, point( x, 3 ), glyph::rest, pal::rest(), s.rest );
    need( status, point( x, 3 ), glyph::heat_up, pal::heat(), s.heat );
    x = kit::text( status, point( 2, 4 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = kit::text( status, point( x, 4 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    kit::text( status, point( x, 4 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );
    kit::text( status, point( 2, 5 ), s.stance_color, s.stance );

    const auto rows = static_cast<int>( s.limbs.size() );
    const auto body = card( area, 14, rows, _( "BODY" ), "B" );
    for( auto i = 0; i < rows; ++i ) {
        const auto &limb = s.limbs[static_cast<size_t>( i )];
        kit::text( body, point( 2, 1 + i ), pal::text(), limb.name );
        kit::bar( body, {
            .at = point( 10, 1 + i ), .width = 10, .value = limb.hp, .max = limb.hp_max,
            .fill = limb.wound.empty() ? limb.color : limb.wound_color
        } );
        kit::text( body, point( 22, 1 + i ), limb.wound_color, limb.wound );
    }
}

} // namespace ui_mockup
