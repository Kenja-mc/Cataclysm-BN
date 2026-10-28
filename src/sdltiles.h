#pragma once

#include <array>
#include <optional>
#if defined(TILES)

#include <string>
#include <memory>

#include "color_loader.h"
#include "point.h"
#include "sdl_wrappers.h"

class cata_tiles;

namespace catacurses
{
enum base_color : short;
class window;
} // namespace catacurses

extern std::shared_ptr<cata_tiles> tilecontext;
extern std::shared_ptr<cata_tiles> overmap_tilecontext;
extern std::array<SDL_Color, color_loader<SDL_Color>::COLOR_NAMES_COUNT> windowsPalette;

// This function may refresh the screen, so it should not be used where tiles
// may be displayed. Actually, this is supposed to be called from init.cpp,
// and only from there.
void load_tileset();
void rescale_tileset( float size );
bool save_screenshot( const std::string &file_path );
void toggle_fullscreen_window();
extern void repoint_overmap_tilecontext();
class item;
/// Cells reserved for a thumbnail, or zero when thumbnails are disabled.
auto item_thumbnail_gutter_cells() -> int;

struct item_thumbnail_options {
    point cell;
    point size;
};

auto register_item_thumbnail( const catacurses::window &win, const item &itm,
                              const item_thumbnail_options &opts ) -> void;
struct window_dimensions {
    point scaled_font_size;
    point window_pos_cell;
    point window_size_cell;
    point window_pos_pixel;
    point window_size_pixel;
};
window_dimensions get_window_dimensions( const catacurses::window &win );
// Get dimensional info of an imaginary normal catacurses::window with the given
// position and size. Unlike real catacurses::window, size can be zero.
window_dimensions get_window_dimensions( point pos, point size );

/// Pointer position and right-button state in window pixels.
struct game_mouse_state {
    point position;
    bool right_down;
};
/// Current pointer state, or nullopt when there is no usable position (the window lacks mouse
/// focus and SDL reports the meaningless origin).
auto get_game_mouse_state() -> std::optional<game_mouse_state>;
/// Pixel pitch and drawable size of the overmap window, including the partial edge tiles that its
/// curses window rounds away. nullopt when an overmap tileset is selected but not loaded.
auto get_overmap_draw_dimensions() -> std::optional<window_dimensions>;
/// Pointer-drag screens call this while waiting for input: right-button presses and releases then
/// wake the wait as timeouts, because they map to no action and a blocking wait would not see them.
void set_pointer_press_wake( bool enable );

auto get_sdl_display_buffer_size() -> point;
auto get_sdl_window_size() -> point;
auto get_sdl_font_size() -> point;
void clear_sdl_display_buffer();
void clear_sdl_display_buffer_before_redraw();
struct sdl_text_outline_options {
    std::string text;
    point pos_pixel = point_zero;
    catacurses::base_color text_color = {};
    catacurses::base_color outline_color = {};
    int outline_thickness = 1;
};
void draw_sdl_text_outlined( const sdl_text_outline_options &opts );

const SDL_Renderer_Ptr &get_sdl_renderer();
const SDL_Window_Ptr &get_sdl_window();

/// Installs the renderer returned by get_sdl_renderer(); tests must provide one
/// before loading tilesets (the game sets it up in init_interface()).
auto set_sdl_renderer( SDL_Renderer_Ptr r ) -> void;

#endif // TILES


