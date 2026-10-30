#include "ui_mockup.h"
#include "ui_mockup_kit.h"

#include <algorithm>
#include <map>
#include <ranges>

#include "avatar.h"
#include "catacharset.h"
#include "options.h"
#include "output.h"

namespace ui_mockup
{

namespace
{

struct slot {
    catacurses::window win;
    rect at;
};

/// Overlay windows of the current frame, reused while their geometry holds.
auto slots = std::vector<slot>();
auto used = size_t{ 0 };

using draw_fn = auto( * )( const canvas &, const hud_snapshot::snapshot & ) -> void;

auto variants() -> const std::map<std::string, draw_fn> & // *NOPAD*
{
    static const auto table = std::map<std::string, draw_fn> {
        { "opus_a", &draw_opus_a }, { "opus_b", &draw_opus_b }, { "opus_c", &draw_opus_c },
        { "m11a_a", &draw_m11a_a }, { "m11a_b", &draw_m11a_b }, { "m11a_c", &draw_m11a_c },
        { "m11b_a", &draw_m11b_a }, { "m11b_b", &draw_m11b_b }, { "m11b_c", &draw_m11b_c },
        { "fusion", &draw_fusion },
        // A bare map, as the background for laying out panels by hand.
        { "map_only", []( const canvas & /*area*/, const hud_snapshot::snapshot & /*s*/ ) {} },
    };
    return table;
}

} // namespace

auto hud_variant() -> std::string { return get_option<std::string>( "HUD_MOCKUP" ); }

auto hud_active() -> bool { return variants().contains( hud_variant() ); }

auto menu_variant() -> std::string { return get_option<std::string>( "ENTER_MENU_MOCKUP" ); }

auto menu_active() -> bool { return menu_variant() != "off"; }

auto draw_hud( const avatar &you, const catacurses::window &w_terrain ) -> void
{
    const auto found = variants().find( hud_variant() );
    if( found == variants().end() ) {
        return;
    }
    const auto area = canvas{
        .origin = point( getbegx( w_terrain ), getbegy( w_terrain ) ),
        .width = is_draw_tiles_mode() ? TERRAIN_WINDOW_TERM_WIDTH : getmaxx( w_terrain ),
        .height = is_draw_tiles_mode() ? TERRAIN_WINDOW_TERM_HEIGHT : getmaxy( w_terrain ),
    };
    used = 0;
    found->second( area, hud_snapshot::read( you ) );
    std::ranges::for_each( slots | std::views::take( used ), []( const slot & s ) {
        wnoutrefresh( s.win );
    } );
}

namespace kit
{

auto panel( const canvas &area, const rect &r ) -> catacurses::window
{
    const auto clipped = rect{
        .at = point( std::clamp( r.at.x, 0, std::max( 0, area.width - 1 ) ),
                     std::clamp( r.at.y, 0, std::max( 0, area.height - 1 ) ) ),
        .width = 0, .height = 0
    };
    const auto w = std::max( 1, std::min( r.width, area.width - clipped.at.x ) );
    const auto h = std::max( 1, std::min( r.height, area.height - clipped.at.y ) );
    const auto origin = area.origin + clipped.at;
    if( used == slots.size() ) {
        slots.push_back( {} );
    }
    auto &s = slots[used++];
    if( !s.win || getmaxx( s.win ) != w || getmaxy( s.win ) != h ||
        getbegx( s.win ) != origin.x || getbegy( s.win ) != origin.y ) {
        s.win = catacurses::newwin( h, w, origin );
    }
    s.at = rect{ .at = clipped.at, .width = w, .height = h };
    werase( s.win );
    return s.win;
}

auto frame( const catacurses::window &w, const frame_options &opts ) -> void
{
    struct glyphs {
        const char *h;
        const char *v;
        const char *tl;
        const char *tr;
        const char *bl;
        const char *br;
    };
    const auto g = opts.style == border::rounded ? glyphs{ "─", "│", "╭", "╮", "╰", "╯" } :
                   opts.style == border::twin ? glyphs{ "═", "║", "╔", "╗", "╚", "╝" } :
                   opts.style == border::ascii ? glyphs{ "-", "|", "+", "+", "+", "+" } :
                   glyphs{ "─", "│", "┌", "┐", "└", "┘" };
    const auto wd = getmaxx( w );
    const auto ht = getmaxy( w );
    if( wd < 2 || ht < 2 ) {
        return;
    }
    hline( w, point( 1, 0 ), wd - 2, opts.color, g.h );
    hline( w, point( 1, ht - 1 ), wd - 2, opts.color, g.h );
    vline( w, point( 0, 1 ), ht - 2, opts.color, g.v );
    vline( w, point( wd - 1, 1 ), ht - 2, opts.color, g.v );
    mvwprintz( w, point_zero, opts.color, g.tl );
    mvwprintz( w, point( wd - 1, 0 ), opts.color, g.tr );
    mvwprintz( w, point( 0, ht - 1 ), opts.color, g.bl );
    mvwprintz( w, point( wd - 1, ht - 1 ), opts.color, g.br );
    if( !opts.title.empty() ) {
        trim_and_print( w, point( 2, 0 ), wd - 4, opts.title_color, " " + opts.title + " " );
    }
    if( !opts.right_title.empty() ) {
        const auto text = " " + opts.right_title + " ";
        const auto x = std::max( 2, wd - 2 - width( text ) );
        trim_and_print( w, point( x, 0 ), wd - 2 - x, opts.right_color, text );
    }
}

auto bar( const catacurses::window &w, const bar_options &opts ) -> void
{
    if( opts.width <= 0 ) {
        return;
    }
    const auto max = std::max( 1, opts.max );
    const auto value = std::clamp( opts.value, 0, max );
    const auto halves = value * opts.width * 2 / max;
    for( auto i = 0; i < opts.width; ++i ) {
        const auto filled = halves - i * 2;
        const auto cell = filled >= 2 ? ( opts.ascii ? "#" : glyph::full ) :
                          filled == 1 ? ( opts.ascii ? "=" : glyph::half ) :
                          ( opts.ascii ? "." : glyph::empty );
        mvwprintz( w, opts.at + point( i, 0 ), filled >= 1 ? opts.fill : opts.empty, cell );
    }
}

auto text( const catacurses::window &w, const point at, const nc_color color,
           const std::string &s ) -> int
{
    const auto room = getmaxx( w ) - at.x;
    if( room <= 0 || at.y < 0 || at.y >= getmaxy( w ) ) {
        return at.x;
    }
    trim_and_print( w, at, room, color, s );
    return at.x + std::min( room, width( s ) );
}

auto text_right( const catacurses::window &w, const int y, const int right, const nc_color color,
                 const std::string &s ) -> void
{
    text( w, point( std::max( 0, right - width( s ) ), y ), color, s );
}

auto hline( const catacurses::window &w, const point at, const int width, const nc_color color,
            const std::string &cell ) -> void
{
    for( auto i = 0; i < width; ++i ) {
        mvwprintz( w, at + point( i, 0 ), color, cell );
    }
}

auto vline( const catacurses::window &w, const point at, const int height, const nc_color color,
            const std::string &cell ) -> void
{
    for( auto i = 0; i < height; ++i ) {
        mvwprintz( w, at + point( 0, i ), color, cell );
    }
}

auto fill( const catacurses::window &w, const rect &r, const nc_color color ) -> void
{
    for( auto y = r.at.y; y < r.at.y + r.height; ++y ) {
        mvwprintz( w, point( r.at.x, y ), color, std::string( std::max( 0, r.width ), ' ' ) );
    }
}

auto width( const std::string &s ) -> int { return utf8_width( remove_color_tags( s ) ); }

} // namespace kit

} // namespace ui_mockup
