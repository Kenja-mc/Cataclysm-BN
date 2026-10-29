#include "ui_mockup_kit.h"

namespace ui_mockup
{

auto draw_opus_c( const canvas &area, const hud_snapshot::snapshot & /*s*/ ) -> void
{
    const auto w = kit::panel( area, { .at = point_zero, .width = 40, .height = 3 } );
    kit::frame( w, { .title = "opus_c: not built yet" } );
}

} // namespace ui_mockup
