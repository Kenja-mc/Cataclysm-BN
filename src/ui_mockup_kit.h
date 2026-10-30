#pragma once

#include <string>

#include "color.h"
#include "cursesdef.h"
#include "hud_snapshot.h"
#include "point.h"

namespace ui_mockup
{

/// The map area a HUD prototype covers, in standard-font cells; (0, 0) is its top-left cell.
struct canvas {
    point origin;
    int width = 0;
    int height = 0;
};

/// A rectangle relative to the canvas.
struct rect {
    point at = point_zero;
    int width = 0;
    int height = 0;
};

/// The deck's glyph set (slide 2, "design language").
namespace glyph
{
inline constexpr auto hp = "♥";
inline constexpr auto stamina = "⚡";
inline constexpr auto focus = "◎";
inline constexpr auto pain = "†";
inline constexpr auto thirst = "○";
inline constexpr auto hunger = "↓";
inline constexpr auto rest = "⏾";
inline constexpr auto heat_up = "▲";
inline constexpr auto heat_down = "▼";
inline constexpr auto weapon = "◆";
inline constexpr auto place = "⌂";
inline constexpr auto safe = "⚠";
inline constexpr auto log = "»";
inline constexpr auto ring = "◔";
inline constexpr auto avatar = "@";
inline constexpr auto dot = "·";
inline constexpr auto full = "█";
inline constexpr auto half = "▓";
inline constexpr auto empty = "░";
} // namespace glyph

/// The deck's palette mapped onto the curses colours the game can draw.
namespace pal
{
inline auto hp() -> nc_color { return c_light_green; }
inline auto danger() -> nc_color { return c_light_red; }
inline auto stamina() -> nc_color { return c_yellow; }
inline auto focus() -> nc_color { return c_light_cyan; }
inline auto thirst() -> nc_color { return c_light_blue; }
inline auto hunger() -> nc_color { return c_brown; }
inline auto rest() -> nc_color { return c_pink; }
inline auto heat() -> nc_color { return c_light_red; }
/// Selection and emphasis.
inline auto accent() -> nc_color { return c_yellow; }
/// Card titles in the rounded-card family.
inline auto warm() -> nc_color { return c_brown; }
inline auto border() -> nc_color { return c_dark_gray; }
inline auto text() -> nc_color { return c_light_gray; }
inline auto muted() -> nc_color { return c_dark_gray; }
inline auto title() -> nc_color { return c_white; }
} // namespace pal

namespace kit
{

/// Opens the next overlay window at `r` on the canvas, cleared to the background. It is
/// presented after the variant returns; never call wnoutrefresh on it.
auto panel( const canvas &area, const rect &r ) -> catacurses::window;

enum class border {
    sharp,   ///< ┌─┐
    rounded, ///< ╭─╮
    twin,    ///< ╔═╗
    ascii,   ///< +-+
};

struct frame_options {
    border style = border::sharp;
    nc_color color = c_dark_gray;
    /// Printed into the top edge at column 2, e.g. "─ LOG ─".
    std::string title = {};
    nc_color title_color = c_light_gray;
    /// Printed into the top edge, right-aligned two cells from the corner.
    std::string right_title = {};
    nc_color right_color = c_dark_gray;
};

/// Frames the whole window.
auto frame( const catacurses::window &w, const frame_options &opts ) -> void;

struct bar_options {
    point at = point_zero;
    int width = 10;
    int value = 0;
    int max = 1;
    nc_color fill = c_light_green;
    nc_color empty = c_dark_gray;
    /// '#' and '.' instead of block glyphs.
    bool ascii = false;
};

/// A horizontal gauge: full cells, one half cell for the remainder, empty cells after.
auto bar( const catacurses::window &w, const bar_options &opts ) -> void;

/// Prints text (colour tags allowed), clipped at the window's right edge; returns the column
/// after the printed text.
auto text( const catacurses::window &w, point at, nc_color color, const std::string &s ) -> int;
/// Prints text so it ends at column `right` (exclusive) on row `y`.
auto text_right( const catacurses::window &w, int y, int right, nc_color color,
                 const std::string &s ) -> void;
/// A horizontal rule of `width` cells starting at `at`.
auto hline( const catacurses::window &w, point at, int width, nc_color color,
            const std::string &cell = "─" ) -> void;
/// A vertical rule of `height` cells starting at `at`.
auto vline( const catacurses::window &w, point at, int height, nc_color color,
            const std::string &cell = "│" ) -> void;
/// Paints `r` (window-relative) with spaces in `color`, so a background colour shows.
auto fill( const catacurses::window &w, const rect &r, nc_color color ) -> void;
/// Display width of `s` without its colour tags.
auto width( const std::string &s ) -> int;

} // namespace kit

/// One function per HUD prototype; each draws only through kit::panel windows.
auto draw_opus_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_opus_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_opus_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_m11a_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_m11a_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_m11a_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_m11b_a( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_m11b_b( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
auto draw_m11b_c( const canvas &area, const hud_snapshot::snapshot &s ) -> void;
/// Fuses the current fork HUD, Opus B and m11b A.
auto draw_fusion( const canvas &area, const hud_snapshot::snapshot &s ) -> void;

} // namespace ui_mockup
