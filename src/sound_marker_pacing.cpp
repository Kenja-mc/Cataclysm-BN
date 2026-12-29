#include "sound_marker_pacing.h"

#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>

#include "avatar.h"
#include "game.h"
#include "options.h"
#include "output.h"
#include "player_activity.h"
#include "sounds.h"

namespace
{

constexpr auto marker_pacing_delay = std::chrono::milliseconds( 250 );
constexpr int marker_pacing_max_pauses = 4;

auto presented_markers = std::vector<sounds::footstep_marker> {};
auto presented_markers_valid = false;
auto presented_marker_paces_left = 0;
auto marker_pacing_pending = false;
auto pacing_activity = static_cast<const player_activity *>( nullptr );

auto marker_pacing_tier( const int age ) -> int
{
    if( !get_option<bool>( "SOUND_MARKER_GLYPH_AGING" ) && is_draw_tiles_mode() ) {
        return std::min( age, 1 );
    }
    return std::min( age, 2 );
}

auto marker_frame_has_age_transition( const std::vector<sounds::footstep_marker> &current ) -> bool
{
    if( !presented_markers_valid ) {
        presented_markers = current;
        presented_markers_valid = true;
        presented_marker_paces_left = marker_pacing_max_pauses;
        return false;
    }
    auto transitioned = false;
    for( const auto &now : current ) {
        const auto old = std::ranges::find_if( presented_markers,
        [&now]( const sounds::footstep_marker & mark ) {
            return mark.pos == now.pos;
        } );
        if( old != presented_markers.end() &&
            marker_pacing_tier( now.age ) > marker_pacing_tier( old->age ) ) {
            transitioned = true;
            break;
        }
    }
    if( !transitioned ) {
        for( const auto &old : presented_markers ) {
            const auto now = std::ranges::find_if( current,
            [&old]( const sounds::footstep_marker & mark ) {
                return mark.pos == old.pos;
            } );
            if( now == current.end() && !g->u.sees( old.pos ) ) {
                transitioned = true;
                break;
            }
        }
    }
    presented_markers = current;
    if( !transitioned || presented_marker_paces_left <= 0 ) {
        return false;
    }
    --presented_marker_paces_left;
    return true;
}

}

auto pace_presented_marker_frame() -> void
{
    if( !get_option<bool>( "SOUND_MARKER_PACING" ) ) {
        return;
    }
    const auto current = sounds::get_footstep_markers();
    if( !( g->u.activity && *g->u.activity ) ) {
        presented_markers = current;
        presented_markers_valid = true;
        presented_marker_paces_left = marker_pacing_max_pauses;
        pacing_activity = nullptr;
        return;
    }
    const auto *activity = g->u.activity.get();
    if( activity != pacing_activity ) {
        pacing_activity = activity;
        presented_marker_paces_left = marker_pacing_max_pauses;
    }
    if( !marker_frame_has_age_transition( current ) ) {
        return;
    }
    if( g->u.in_skip_state ) {
        std::this_thread::sleep_for( marker_pacing_delay );
    } else {
        marker_pacing_pending = true;
    }
}

auto flush_marker_pacing() -> void
{
    if( !marker_pacing_pending ) {
        return;
    }
    marker_pacing_pending = false;
    std::this_thread::sleep_for( marker_pacing_delay );
}

auto reset_marker_pacing() -> void
{
    presented_markers_valid = false;
    presented_marker_paces_left = 0;
    marker_pacing_pending = false;
    pacing_activity = nullptr;
}

auto forget_presented_markers() -> void
{
    presented_markers_valid = false;
    presented_marker_paces_left = 0;
    pacing_activity = nullptr;
}
