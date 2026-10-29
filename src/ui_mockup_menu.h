#pragma once

#include "action.h"

namespace ui_mockup
{

/// Runs the Enter menu prototype chosen by ENTER_MENU_MOCKUP until the player picks an action
/// or closes it; ACTION_NULL when closed.
auto run_action_menu() -> action_id;

} // namespace ui_mockup
