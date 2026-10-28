#include "nav_history.h"

#include <optional>

namespace
{

/// The screen Forward returns to. One entry is enough because a new navigation replaces it.
std::optional<nav_history::screen_opener> last_left_screen;

} // namespace

namespace nav_history
{

void run_screen( const screen_opener &open )
{
    if( !open ) {
        return;
    }
    // A fresh navigation replaces what Forward would have reopened.
    last_left_screen.reset();
    open();
    last_left_screen = open;
}

bool go_forward()
{
    if( !last_left_screen ) {
        return false;
    }
    // Copy first: the reopened screen may itself leave and replace the entry.
    const screen_opener open = *last_left_screen;
    open();
    last_left_screen = open;
    return true;
}

void clear()
{
    last_left_screen.reset();
}

} // namespace nav_history
