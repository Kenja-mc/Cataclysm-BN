#include "ui_mockup_kit.h"

#include <algorithm>
#include <ranges>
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

auto groups_width( const std::vector<std::vector<segment>> &groups ) -> int
{
    auto total = 0;
    for( const auto &g : groups ) {
        for( const auto &part : g ) {
            total += kit::width( part.text ) + 1;
        }
        total += 2;
    }
    return total;
}

/// Date · place · weather · light · safe, as the deck's corner line reads.
auto corner_groups( const hud_snapshot::snapshot &s ) -> std::vector<std::vector<segment>>
{
    auto out = std::vector<std::vector<segment>> {
        { { .text = s.date + " " + s.time, .color = pal::title() } },
        { { .text = glyph::place }, { .text = s.place } },
        { { .text = s.weather, .color = s.weather_color } },
        { { .text = s.light, .color = s.light_color } },
    };
    if( s.safe_mode ) {
        out.push_back( { { .text = string_format( "[%s %s]", glyph::safe, _( "safe" ) ), .color = s.safe_color } } );
    }
    return out;
}

auto need_groups( const hud_snapshot::snapshot &s ) -> std::vector<std::vector<segment>>
{
    const auto one = []( const char *icon, const nc_color color, const hud_snapshot::need & n ) {
        return std::vector<segment> {
            { .text = icon, .color = color },
            { .text = n.fine ? std::string( _( "ok" ) ) : n.text, .color = n.fine ? pal::text() : n.color }
        };
    };
    return {
        one( glyph::thirst, pal::thirst(), s.thirst ), one( glyph::hunger, pal::hunger(), s.hunger ),
        one( glyph::rest, pal::rest(), s.rest ), one( glyph::heat_up, pal::heat(), s.heat )
    };
}

struct box_options {
    rect at;
    nc_color color = c_dark_gray;
    std::string title = {};
    nc_color title_color = c_brown;
};

/// A rounded card drawn inside a panel, for cards nested in a deck or rail.
auto box( const catacurses::window &w, const box_options &opts ) -> void
{
    const auto &r = opts.at;
    if( r.width < 2 || r.height < 2 ) {
        return;
    }
    kit::hline( w, r.at + point( 1, 0 ), r.width - 2, opts.color );
    kit::hline( w, r.at + point( 1, r.height - 1 ), r.width - 2, opts.color );
    kit::vline( w, r.at + point( 0, 1 ), r.height - 2, opts.color );
    kit::vline( w, r.at + point( r.width - 1, 1 ), r.height - 2, opts.color );
    kit::text( w, r.at, opts.color, "╭" );
    kit::text( w, r.at + point( r.width - 1, 0 ), opts.color, "╮" );
    kit::text( w, r.at + point( 0, r.height - 1 ), opts.color, "╰" );
    kit::text( w, r.at + point( r.width - 1, r.height - 1 ), opts.color, "╯" );
    if( !opts.title.empty() ) {
        kit::text( w, r.at + point( 2, 0 ), opts.title_color, " " + opts.title + " " );
    }
}

/// The deck shows item art here; a text cell can only offer the item's map symbol.
auto thumbnail( const catacurses::window &w, const point at, const hud_snapshot::carried &item ) -> void
{
    box( w, { .at = { .at = at, .width = 7, .height = 3 }, .color = pal::border() } );
    kit::text( w, at + point( 3, 1 ), item.color, item.symbol );
}

auto slot_row( const catacurses::window &w, const point at, const int count, const int lit,
               const hud_snapshot::snapshot &s ) -> int
{
    for( auto i = 0; i < count; ++i ) {
        const auto x = at.x + i * 6;
        const auto hot = i + 1 == lit;
        box( w, { .at = { .at = point( x, at.y ), .width = 5, .height = 3 }, .color = hot ? pal::accent() : pal::border() } );
        kit::text( w, point( x + 1, at.y + 1 ), hot ? pal::accent() : pal::text(), std::to_string( i + 1 ) );
        if( static_cast<size_t>( i ) < s.loadout.size() ) {
            kit::text( w, point( x + 3, at.y + 1 ), s.loadout[static_cast<size_t>( i )].color,
                       s.loadout[static_cast<size_t>( i )].symbol );
        }
    }
    return at.x + count * 6;
}

auto worst_limb( const hud_snapshot::snapshot &s ) -> const hud_snapshot::limb * // *NOPAD*
{
    const auto found = std::ranges::min_element( s.limbs, {}, []( const auto & l ) {
        return l.hp_max > 0 ? l.hp * 100 / l.hp_max : 100;
    } );
    return found == s.limbs.end() ? nullptr : &*found;
}

auto strip( const canvas &area, const point at, const std::vector<std::vector<segment>> &groups ) -> void
{
    const auto w = kit::panel( area, { .at = at, .width = groups_width( groups ) + 2, .height = 1 } );
    print_groups( w, point( 1, 0 ), groups );
}

} // namespace

auto draw_m11b_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    strip( area, point( 1, 0 ), corner_groups( s ) );

    constexpr auto deck_height = 10;
    const auto deck = kit::panel( area, {
        .at = point( 0, area.height - deck_height ), .width = area.width, .height = deck_height
    } );
    kit::frame( deck, {
        .style = kit::border::rounded, .color = pal::border(), .title = _( "BOTTOM DECK" ),
        .title_color = pal::warm()
    } );

    box( deck, { .at = { .at = point( 2, 1 ), .width = 42, .height = 5 }, .color = pal::border() } );
    if( !s.loadout.empty() && s.armed ) {
        thumbnail( deck, point( 4, 2 ), s.loadout.front() );
    }
    kit::text( deck, point( 13, 2 ), pal::title(), s.weapon );
    auto x = kit::text( deck, point( 13, 3 ), pal::accent(), s.gun ? s.ammo : s.style );
    kit::text( deck, point( x + ( x > 13 ? 1 : 0 ), 3 ), pal::text(),
               std::string( x > 13 ? std::string( glyph::dot ) + " " : "" ) + glyph::weapon + " " + _( "wielded" ) );

    x = slot_row( deck, point( 47, 2 ), 6, 1, s );

    box( deck, { .at = { .at = point( x + 3, 1 ), .width = 26, .height = 5 }, .color = pal::border(),
                 .title = _( "AMMO" ), .title_color = pal::warm() } );
    kit::text( deck, point( x + 5, 2 ), s.gun ? pal::accent() : pal::muted(), s.gun ? s.ammo : _( "no gun" ) );

    x = kit::text( deck, point( 2, 7 ), s.hp_color, glyph::hp );
    kit::bar( deck, { .at = point( x + 1, 7 ), .width = 8, .value = s.hp_percent, .max = 100, .fill = s.hp_color } );
    x += 11;
    if( const auto *limb = worst_limb( s ); limb != nullptr && limb->hp < limb->hp_max ) {
        x = kit::text( deck, point( x, 7 ), limb->wound.empty() ? limb->color : limb->wound_color, limb->name );
        kit::bar( deck, { .at = point( x + 1, 7 ), .width = 4, .value = limb->hp, .max = limb->hp_max, .fill = limb->color } );
        x += 7;
    }
    x = kit::text( deck, point( x + 2, 7 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = kit::text( deck, point( x, 7 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    kit::text( deck, point( x, 7 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );
    const auto needs = need_groups( s );
    print_groups( deck, point( area.width - groups_width( needs ) - 3, 7 ), needs );
}

auto draw_m11b_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    constexpr auto rail_width = 38;
    const auto rail = kit::panel( area, {
        .at = point( area.width - rail_width, 0 ), .width = rail_width, .height = area.height
    } );
    kit::frame( rail, {
        .style = kit::border::rounded, .color = pal::border(), .title = _( "LOADOUT" ), .title_color = pal::warm()
    } );
    const auto cards = std::min<int>( 4, static_cast<int>( s.loadout.size() ) );
    for( auto i = 0; i < cards; ++i ) {
        const auto &item = s.loadout[static_cast<size_t>( i )];
        const auto y = 2 + i * 6;
        const auto lit = i == 0;
        box( rail, { .at = { .at = point( 1, y ), .width = rail_width - 2, .height = 5 },
                     .color = lit ? pal::accent() : pal::border() } );
        thumbnail( rail, point( 3, y + 1 ), item );
        kit::text( rail, point( 11, y + 1 ), pal::accent(), std::to_string( i + 1 ) );
        kit::text( rail, point( 13, y + 1 ), pal::title(), utf8_truncate( item.name, rail_width - 16 ) );
        const auto detail = lit && s.armed ? std::string( glyph::weapon ) + " " + _( "wielded" ) +
                            ( item.detail.empty() ? std::string() : " " + std::string( glyph::dot ) + " " + item.detail ) :
                            item.detail;
        kit::text( rail, point( 11, y + 2 ), pal::text(), detail );
    }
    auto y = 2 + cards * 6 + 1;
    kit::text( rail, point( 2, y ), s.hp_color, string_format( "%s %d%%", glyph::hp, s.hp_percent ) );
    const auto needs = need_groups( s );
    print_groups( rail, point( 2, y + 2 ), { needs[0], needs[1] } );
    print_groups( rail, point( 2, y + 3 ), { needs[2], needs[3] } );
    auto x = kit::text( rail, point( 2, y + 5 ), s.pain_level > 0 ? pal::danger() : pal::text(),
                        string_format( "%s%d", glyph::pain, s.pain_level ) );
    x = kit::text( rail, point( x + 4, y + 5 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = kit::text( rail, point( x, y + 5 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    kit::text( rail, point( x, y + 5 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );

    strip( area, point( 1, area.height - 2 ), corner_groups( s ) );
}

auto draw_m11b_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void
{
    const auto gauges = kit::panel( area, { .at = point_zero, .width = area.width, .height = 3 } );
    kit::frame( gauges, { .style = kit::border::rounded, .color = pal::border() } );
    const auto gauge = [&]( const int x, const char *icon, const nc_color color, const std::string & value,
    const nc_color value_color ) {
        auto end = kit::text( gauges, point( x, 1 ), pal::muted(), glyph::ring );
        end = kit::text( gauges, point( end + 1, 1 ), color, icon );
        return kit::text( gauges, point( end + 1, 1 ), value_color, value ) + 4;
    };
    const auto need_value = []( const hud_snapshot::need & n ) {
        return n.fine ? std::string( _( "ok" ) ) : n.text;
    };
    auto x = gauge( 2, glyph::hp, s.hp_color, std::to_string( s.hp_percent ), pal::text() );
    x = gauge( x, glyph::thirst, pal::thirst(), need_value( s.thirst ), s.thirst.fine ? pal::text() : s.thirst.color );
    x = gauge( x, glyph::hunger, pal::hunger(), need_value( s.hunger ), s.hunger.fine ? pal::text() : s.hunger.color );
    x = gauge( x, glyph::rest, pal::rest(), need_value( s.rest ), s.rest.fine ? pal::text() : s.rest.color );
    x = gauge( x, glyph::pain, pal::danger(), std::to_string( s.pain_level ), pal::text() );
    x = kit::text( gauges, point( x + 4, 1 ), pal::title(), s.date + " " + s.time );
    if( s.safe_mode ) {
        x = kit::text( gauges, point( x, 1 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
        kit::text( gauges, point( x, 1 ), s.safe_color, string_format( "[%s %s]", glyph::safe, _( "safe" ) ) );
    }

    strip( area, point( 1, 3 ), {
        { { .text = glyph::place }, { .text = s.place } },
        { { .text = s.weather, .color = s.weather_color } },
        { { .text = s.light, .color = s.light_color } },
    } );

    constexpr auto log_width = 48;
    constexpr auto log_rows = 4;
    const auto log = kit::panel( area, { .at = point( 4, 6 ), .width = log_width, .height = log_rows + 3 } );
    kit::frame( log, { .style = kit::border::rounded, .color = pal::border(), .title = _( "LOG" ), .title_color = pal::warm() } );
    auto lines = std::vector<std::string>();
    for( const auto &msg : s.log ) {
        for( const auto &line : foldstring( msg, log_width - 6 ) ) {
            lines.push_back( line );
        }
    }
    const auto first = std::max( 0, static_cast<int>( lines.size() ) - log_rows );
    for( auto i = first; i < static_cast<int>( lines.size() ); ++i ) {
        kit::text( log, point( 2, 2 + i - first ), pal::text(),
                   std::string( glyph::log ) + " " + lines[static_cast<size_t>( i )] );
    }

    const auto bar = kit::panel( area, { .at = point( 0, area.height - 5 ), .width = area.width, .height = 5 } );
    kit::frame( bar, { .style = kit::border::rounded, .color = pal::border() } );
    kit::text( bar, point( 3, 1 ), pal::title(), glyph::avatar );
    slot_row( bar, point( 8, 1 ), 9, 2, s );
    x = kit::text( bar, point( 70, 2 ), s.weight_color, string_format( "%.1f kg", s.weight_kg ) );
    x = kit::text( bar, point( x, 2 ), pal::muted(), std::string( " " ) + glyph::dot + " " );
    kit::text( bar, point( x, 2 ), s.volume_color, string_format( "%.1f L", s.volume_l ) );
}

} // namespace ui_mockup
