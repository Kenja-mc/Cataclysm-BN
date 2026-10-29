#include "ui_mockup_kit.h"

#include <algorithm>
#include <ranges>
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
            x = kit::text( w, point( x, at.y ), pal::muted(),
                           std::string( "  " ) + glyph::dot + "  " );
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

/// Time · place · weather · light · safe — one group list, used by every variant.
auto corner_groups( const hud_snapshot::snapshot &s ) -> std::vector<std::vector<segment>>
{
    auto out = std::vector<std::vector<segment>> {
        { { .text = s.date + " " + s.time } },
        { { .text = glyph::place }, { .text = s.place, .color = pal::title() } },
        { { .text = s.weather, .color = s.weather_color } },
        { { .text = s.light, .color = s.light_color } },
    };
    if( s.safe_mode ) {
        out.push_back( { { .text = std::string( glyph::safe ) + " " + _( "safe" ),
                           .color = s.safe_color } } );
    }
    return out;
}

auto need_group( const char *icon, const nc_color icon_color,
                 const hud_snapshot::need &n ) -> std::vector<segment>
{
    return {
        { .text = icon, .color = icon_color },
        { .text = n.fine ? std::string( _( "ok" ) ) : n.text, .color = n.fine ? pal::text() : n.color }
    };
}

/// A gauge with its glyph drawn to the left, e.g. `○▓▓░`.
auto glyph_bar( const catacurses::window &w, point at, const char *icon, const nc_color icon_color,
                int value, int max, const nc_color fill ) -> int
{
    auto x = kit::text( w, at, icon_color, icon );
    for( auto i = 0; i < 3; ++i ) {
        const auto frac = value * 3 / std::max( 1, max );
        const auto color = i < frac ? fill : pal::muted();
        x = kit::text( w, point( x, at.y ), color, i < frac ? glyph::full : glyph::empty );
    }
    return x;
}

/// The deck's card title, e.g. "wielded" and "ammo".
auto card( const catacurses::window &w, const std::string &title ) -> void
{
    kit::frame( w, { .style = kit::border::rounded, .color = pal::border(), .title = title,
                     .title_color = pal::warm(), .right_title = "", .right_color = pal::muted() } );
}

/// The weapon's coloured symbol in brackets, standing in for a sprite.
auto symbol_box( const catacurses::window &w, point at, const nc_color color,
                 const std::string &symbol ) -> void
{
    kit::text( w, at, pal::muted(), "[" );
    kit::text( w, point( at.x + 1, at.y ), color, symbol.empty() ? "?" : symbol );
    kit::text( w, point( at.x + 2, at.y ), pal::muted(), "]" );
}

} // namespace

auto draw_m11b_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    if( area.height < 10 ) {
        return;
    }
    const auto deck_top = area.height - 7;

    // The tiles build paints its tile-name tooltip over the map's top rows, so the corner line
    // lives on the deck's top border instead of the free map area.
    auto corner_title = std::string();
    for( const auto &g : corner_groups( s ) ) {
        for( const auto &seg : g ) {
            if( !corner_title.empty() ) {
                corner_title += std::string( " " ) + glyph::dot + " ";
            }
            corner_title += seg.text;
        }
    }

    // Deck: twin frame over six rows, with a light divider above the vitals row.
    const auto deck = kit::panel( area, { .at = point( 0, deck_top ), .width = area.width,
                                          .height = 7 } );
    kit::frame( deck, { .style = kit::border::twin, .color = pal::border(),
                        .title = _( "bottom deck" ), .title_color = pal::warm(),
                        .right_title = corner_title, .right_color = pal::muted() } );
    kit::hline( deck, point( 1, 4 ), area.width - 2, pal::border(), glyph::full );

    // Card row inside the deck: wielded card, six quick slots, ammo card.
    const auto slot_count = 6;
    constexpr auto slot_width = 4;
    constexpr auto slot_gap = 0;
    const auto slots_total = slot_count * slot_width + ( slot_count - 1 ) * slot_gap;
    const auto wielded_width = std::clamp( ( area.width - slots_total ) * 30 / 100, 16, 22 );
    const auto ammo_width = std::clamp( ( area.width - slots_total ) * 30 / 100, 14, 20 );
    const auto slots_x = ( area.width - slots_total ) / 2;

    const auto wielded = kit::panel( area, { .at = point( 2, deck_top + 1 ),
                                             .width = wielded_width, .height = 3 } );
    card( wielded, _( "wielded" ) );
    symbol_box( wielded, point( 2, 1 ), s.weapon_color, s.weapon_symbol );
    kit::text( wielded, point( 2, 2 ), pal::title(), s.weapon );

    const auto ammo = kit::panel( area, { .at = point( area.width - 2 - ammo_width, deck_top + 1 ),
                                          .width = ammo_width, .height = 3 } );
    card( ammo, _( "ammo" ) );
    if( s.gun && !s.ammo.empty() ) {
        kit::text( ammo, point( 2, 1 ), pal::text(), s.ammo );
    } else if( !s.style.empty() ) {
        kit::text( ammo, point( 2, 1 ), pal::muted(), s.style );
    }

    for( auto i = 0; i < slot_count; ++i ) {
        const auto box = kit::panel( area, { .at = point( slots_x + i * ( slot_width + slot_gap ),
                                                          deck_top + 1 ),
                                             .width = slot_width, .height = 3 } );
        kit::frame( box, { .style = kit::border::sharp, .color = pal::border(), .title = "",
                           .title_color = pal::muted(), .right_title = "",
                           .right_color = pal::muted() } );
        kit::text( box, point( 1, 0 ), i == 0 ? pal::accent() : pal::muted(),
                   std::to_string( i + 1 ) );
        if( i < static_cast<int>( s.loadout.size() ) && i > 0 ) {
            const auto &item = s.loadout[static_cast<size_t>( i )];
            kit::text( box, point( 1, 1 ), item.color, item.symbol.empty() ? "?" : item.symbol );
        }
    }

    // Vitals row along the deck's bottom line (window-relative; the frame owns row 0).
    constexpr auto y = 5;
    auto x = kit::text( deck, point( 2, y ), pal::hp(), glyph::hp );
    x = kit::text( deck, point( x, y ), pal::hp(), glyph::hp );
    kit::bar( deck, { .at = point( x, y ), .width = 6, .value = s.hp_percent, .max = 100,
                      .fill = s.hp_color, .empty = pal::muted() } );
    x += 7;
    const auto wound = std::ranges::find_if( s.limbs, []( const hud_snapshot::limb & l ) {
        return !l.wound.empty();
    } );
    if( wound == s.limbs.end() ) {
        x = kit::text( deck, point( x, y ), pal::muted(), _( "healthy" ) );
    } else {
        x = kit::text( deck, point( x, y ), wound->color, wound->name );
        kit::bar( deck, { .at = point( x + 1, y ), .width = 3, .value = wound->hp,
                          .max = std::max( 1, wound->hp_max ), .fill = wound->wound_color,
                          .empty = pal::muted() } );
        x += 5;
    }

    x = print_groups( deck, point( x + 2, y ), {
        { { .text = s.weight + " " + glyph::dot + " " + s.volume } }
    } );
    x = kit::text( deck, point( x, y ), pal::muted(), std::string( "  " ) + glyph::dot + "  " );
    x = kit::text( deck, point( x, y ), pal::heat(), std::to_string( s.pain_level ) );
    for( const auto &g : { need_group( glyph::thirst, pal::thirst(), s.thirst ),
                           need_group( glyph::hunger, pal::hunger(), s.hunger ),
                           need_group( glyph::rest, pal::rest(), s.rest ),
                           need_group( glyph::heat_up, pal::heat(), s.heat ) } ) {
        x = print_groups( deck, point( x + 2, y ), { g } );
    }
}

auto draw_m11b_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto rail_width = std::clamp( area.width * 17 / 100, 25, 30 );
    const auto rail = kit::panel( area, { .at = point( area.width - rail_width, 0 ),
                                          .width = rail_width, .height = area.height } );
    kit::frame( rail, { .style = kit::border::twin, .color = pal::border(), .title = _( "LOADOUT" ),
                        .title_color = pal::warm(), .right_title = "", .right_color = pal::muted() } );

    // Chunky loadout cards: three rows each, a light rule between.
    const auto cards = std::min( 4, std::max( 0, static_cast<int>( s.loadout.size() ) ) );
    auto y = 1;
    for( auto i = 0; i < cards; ++i ) {
        const auto &item = s.loadout[static_cast<size_t>( i )];
        const auto sym = item.symbol.empty() ? std::string( glyph::full ) : item.symbol;
        symbol_box( rail, point( 2, y ), item.color, sym );
        kit::text( rail, point( 6, y ), pal::title(), item.name );
        kit::text_right( rail, y, rail_width - 2, pal::muted(), std::to_string( i + 1 ) );
        kit::text( rail, point( 6, y + 1 ), pal::muted(), item.detail );
        y += 2;
        if( i + 1 < cards ) {
            kit::hline( rail, point( 1, y ), rail_width - 2, pal::border() );
            y++;
        }
    }

    // HP, needs, weight — pinned to the bottom of the rail.
    auto by = area.height - 5;
    auto x = kit::text( rail, point( 2, by ), pal::hp(), glyph::hp );
    x = kit::text( rail, point( x, by ), pal::hp(), glyph::hp );
    x = kit::text( rail, point( x, by ), pal::text(), string_format( "%d%%", s.hp_percent ) );
    ( void )x;

    by++;
    x = kit::text( rail, point( 2, by ), pal::heat(), std::to_string( s.pain_level ) );
    x = glyph_bar( rail, point( x + 2, by ), glyph::thirst, pal::thirst(), s.thirst.fine ? 3 : 1, 3,
                   pal::thirst() );
    x = glyph_bar( rail, point( x + 2, by ), glyph::hunger, pal::hunger(), s.hunger.fine ? 3 : 1, 3,
                   pal::hunger() );
    by++;
    x = glyph_bar( rail, point( 2, by ), glyph::rest, pal::rest(), s.rest.fine ? 3 : 1, 3,
                   pal::rest() );
    x = kit::text( rail, point( x + 2, by ), pal::heat(), glyph::heat_up );
    x = kit::text( rail, point( x, by ), pal::text(),
                   s.heat.fine ? std::string( _( "ok" ) ) : s.heat.text );
    ( void )x;
    by++;

    kit::text( rail, point( 2, by ), pal::text(), s.weight + " " + glyph::dot + " " + s.volume );

    // Time and place line in the map's bottom-left corner, clear of the rail.
    const auto lines = corner_groups( s );
    const auto map_width = area.width - rail_width;
    const auto corner = kit::panel( area, { .at = point( 0, area.height - 5 ),
                                            .width = map_width, .height = 2 } );
    print_groups( corner, point( 2, 0 ), { lines[0], lines[1], lines[2] } );
    auto rest = std::vector<std::vector<segment>> { lines[3] };
    if( lines.size() > 4 ) {
        rest.push_back( lines[4] );
    }
    print_groups( corner, point( 2, 1 ), rest );
}

auto draw_m11b_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    if( area.height < 12 ) {
        return;
    }
    // Cockpit strip: five ring gauges, then the corner line.
    const auto top = kit::panel( area, { .at = point_zero, .width = area.width, .height = 3 } );
    kit::frame( top, { .style = kit::border::twin, .color = pal::border(), .title = _( "gauges" ),
                       .title_color = pal::warm(), .right_title = "", .right_color = pal::muted() } );

    // Each ring gauge is a ring glyph, a vital glyph and its value or word.
    const auto gauges = std::vector<std::pair<const char *, segment>> {
        { glyph::hp, { .text = string_format( "%d", s.hp_percent ), .color = pal::hp() } },
        { glyph::thirst, { .text = s.thirst.fine ? std::string( _( "ok" ) ) : s.thirst.text,
                           .color = s.thirst.fine ? pal::text() : pal::thirst() } },
        { glyph::hunger, { .text = s.hunger.fine ? std::string( _( "ok" ) ) : s.hunger.text,
                           .color = s.hunger.fine ? pal::text() : pal::hunger() } },
        { glyph::rest, { .text = s.rest.fine ? std::string( _( "ok" ) ) : s.rest.text,
                         .color = s.rest.fine ? pal::text() : pal::rest() } },
        { glyph::pain, { .text = std::to_string( s.pain_level ),
                         .color = s.pain_level == 0 ? pal::text() : pal::heat() } },
    };
    auto x = 2;
    for( const auto &[icon, value] : gauges ) {
        x = kit::text( top, point( x, 1 ), pal::muted(), glyph::ring );
        x = kit::text( top, point( x, 1 ), value.color, icon );
        x = kit::text( top, point( x, 1 ), value.color, value.text ) + 2;
    }
    x = print_groups( top, point( x, 1 ), { { { .text = s.date + " " + s.time } },
                                            { { .text = glyph::place },
                                              { .text = s.place, .color = pal::title() } },
                                            { { .text = s.weather, .color = s.weather_color } },
                                            { { .text = s.light, .color = s.light_color } } } );
    if( s.safe_mode ) {
        kit::text( top, point( x + 2, 1 ), s.safe_color,
                   std::string( "[" ) + glyph::safe + "]" );
    }

    // The message log floats over the map's upper-left.
    const auto log_width = std::clamp( area.width * 14 / 100, 20, 30 );
    const auto log = kit::panel( area, { .at = point( 3, 6 ), .width = log_width, .height = 5 } );
    card( log, _( "log" ) );
    const auto rows = 3;
    const auto first = std::max( 0, static_cast<int>( s.log.size() ) - rows );
    for( auto i = first; i < static_cast<int>( s.log.size() ); ++i ) {
        kit::text( log, point( 2, 1 + i - first ), pal::text(),
                   std::string( glyph::log ) + " " + s.log[static_cast<size_t>( i )] );
    }

    // Slots strip at the bottom: avatar button and nine numbered slots, load at the right.
    const auto slots = kit::panel( area, { .at = point( 0, area.height - 3 ), .width = area.width,
                                           .height = 3 } );
    kit::frame( slots, { .style = kit::border::twin, .color = pal::border(), .title = _( "slots" ),
                         .title_color = pal::warm(), .right_title = "", .right_color = pal::muted() } );
    constexpr auto box_width = 4;
    constexpr auto box_gap = 1;
    auto sx = 2;
    const auto avatar = kit::panel( area, { .at = point( sx, area.height - 2 ),
                                            .width = box_width, .height = 1 } );
    kit::text( avatar, point_zero, pal::muted(), "[" );
    kit::text( avatar, point( 1, 0 ), pal::title(), glyph::avatar );
    kit::text( avatar, point( 2, 0 ), pal::muted(), "]" );
    sx += box_width + box_gap;
    for( auto i = 0; i < 9; ++i ) {
        const auto box = kit::panel( area, { .at = point( sx, area.height - 2 ),
                                             .width = box_width, .height = 1 } );
        kit::text( box, point_zero, pal::muted(), "[" );
        kit::text( box, point( 1, 0 ), i == 1 ? pal::accent() : pal::muted(),
                   std::to_string( i + 1 ) );
        kit::text( box, point( 2, 0 ), pal::text(),
                   i < static_cast<int>( s.loadout.size() ) &&
                   !s.loadout[static_cast<size_t>( i )].symbol.empty()
                   ? s.loadout[static_cast<size_t>( i )].symbol : glyph::full );
        kit::text( box, point( 3, 0 ), pal::muted(), "]" );
        sx += box_width + box_gap;
    }
    kit::text_right( slots, 1, area.width - 2, pal::text(), s.weight + " " + glyph::dot + " " + s.volume );
}

} // namespace ui_mockup