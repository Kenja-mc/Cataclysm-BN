#include "ui_mockup_kit.h"

namespace ui_mockup
{

auto draw_m11b_a( const canvas &area, const hud_snapshot::snapshot & /*s*/ ) -> void
{
    const auto w = kit::panel( area, { .at = point_zero, .width = 40, .height = 3 } );
    kit::frame( w, { .title = "m11b_a: not built yet" } );
}

auto draw_m11b_b( const canvas &area, const hud_snapshot::snapshot & /*s*/ ) -> void
{
    const auto w = kit::panel( area, { .at = point_zero, .width = 40, .height = 3 } );
    kit::frame( w, { .title = "m11b_b: not built yet" } );
}

auto draw_m11b_c( const canvas &area, const hud_snapshot::snapshot & /*s*/ ) -> void
{
    const auto w = kit::panel( area, { .at = point_zero, .width = 40, .height = 3 } );
    kit::frame( w, { .title = "m11b_c: not built yet" } );
}

} // namespace ui_mockup
