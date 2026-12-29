#include "icon_font.h"

auto icon_font::bundled() -> bool
{
#if defined(TILES)
    return true;
#else
    return false;
#endif
}
