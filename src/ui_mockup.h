#pragma once

#include <string>

class avatar;

namespace catacurses
{
class window;
} // namespace catacurses

/// Prototype HUD layouts and Enter menus from the UI mockup deck, chosen by the HUD_MOCKUP and
/// ENTER_MENU_MOCKUP options so each design can be judged in the running game.
namespace ui_mockup
{

/// The selected HUD prototype, "off" when the normal HUD draws.
auto hud_variant() -> std::string;
/// A HUD prototype replaces the sidebar and the floating HUD windows.
auto hud_active() -> bool;
/// Paints the selected prototype as windows over the map; call after the map is refreshed.
auto draw_hud( const avatar &you, const catacurses::window &w_terrain ) -> void;

/// The selected Enter menu prototype, "off" when the normal menu opens.
auto menu_variant() -> std::string;
auto menu_active() -> bool;

} // namespace ui_mockup
