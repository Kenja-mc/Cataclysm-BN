#pragma once

#include <functional>

/**
 * History of the screens opened from the map.
 *
 * The game has no generic screen stack: each screen is a function that owns its own state and
 * returns when the player leaves it. Only screens the map itself opens can therefore be entered
 * again, and this module remembers exactly those. Back is the screen's own Cancel: every screen
 * already defines what leaving means, so no state has to be kept for it. Forward reopens the
 * screen the player left most recently, rebuilt from the current world state.
 */
namespace nav_history
{

/// A screen the map can run again from scratch, such as the bionics page or the overmap.
using screen_opener = std::function<void()>;

/**
 * Runs one map-level screen as a navigation step and remembers it for Forward.
 *
 * Opening a screen by its own key replaces the remembered screen: like a browser, a new
 * navigation drops the forward branch.
 */
void run_screen( const screen_opener &open );

/// Reopens the screen the player left most recently. Returns false when there is none.
bool go_forward();

/// Drops the remembered screen, for a world or character change.
void clear();

} // namespace nav_history
