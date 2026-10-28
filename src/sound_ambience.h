#pragma once

#include <array>
#include <string>
#include <utility>

#include "calendar.h"
#include "weather/weather_type.h"

namespace sfx
{

/**
 * One continuous ambient layer.  Beds are independent: several can play at
 * once (for example daytime birds plus drizzle), and each has its own mixer
 * channel so a transition can crossfade instead of cutting.
 */
enum class ambient_bed : int {
    outdoors_day = 0,
    outdoors_night,
    underground,
    indoors,
    indoors_rain,
    weather_drizzle,
    weather_rain,
    weather_thunder,
    weather_flurries,
    weather_snowstorm,
    weather_snow,
    wind,
    city,
    horde,
    _LAST
};

inline constexpr int ambient_bed_count = static_cast<int>( ambient_bed::_LAST );

/** Stable name used by transition logs and tests. */
auto ambient_bed_name( ambient_bed bed ) -> const char *;

/**
 * Everything the decision needs, and nothing else.  Building one is cheap;
 * the only expensive fields, city distance and horde presence, stay empty
 * until a decision is actually due (see do_ambient()).
 */
struct ambient_snapshot {
    bool master_enabled = false;
    bool night = false;
    bool underground = false;
    bool sheltered = false;
    bool deaf = false;
    bool sleeping = false;
    bool rains = false;
    int windspeed = 0;
    weather_sound_category weather = weather_sound_category::silent;
    int city_distance = -1;  // submaps outside city bounds, clamped to 0 inside; -1 = no city
    int horde_distance = -1; // tiles to nearest monster sound this turn; -1 = none
    int horde_count = 0;     // monster sounds inside the hearing range
    std::array<bool, ambient_bed_count> enabled_beds{};

    friend auto operator==( const ambient_snapshot &, const ambient_snapshot & ) -> bool = default;
};

struct ambient_decision {
    std::array<bool, ambient_bed_count> wanted{};
    std::array<int, ambient_bed_count> gain{}; // 0..128 before the ambience slider
};

enum class ambient_transition : int { stop, start, keep };

/**
 * What playback must do for each bed.  A wanted bed that is not playing
 * starts; a bed that is playing but no longer wanted stops.  This is the stale
 * loop guard: there is no "leave it running" default.
 */
auto diff_ambient( const ambient_decision &decision,
                   const std::array<bool, ambient_bed_count> &playing )
-> std::array<ambient_transition, ambient_bed_count>;

/** Whether a decision should run now.  Unchanged snapshots wait for the gate. */
auto ambient_decision_due( bool snapshot_changed, const time_point &now,
                           const time_point &next_decision, bool forced ) -> bool;

/** Pure policy: snapshot in, wanted beds out.  No globals and no SDL. */
auto evaluate_ambient( const ambient_snapshot &snapshot ) -> ambient_decision;

/** Re-read the ambience options once per option change. */
void refresh_ambient_options();

/** Read the current world into a snapshot.  Does not query the overmap. */
auto make_ambient_snapshot() -> ambient_snapshot;

/** City distance for the player's current position; -1 when no city exists. */
auto ambient_city_distance() -> int;

/**
 * Nearest monster-origin sound and how many are in range.  Reads the existing
 * sound-event cache; only called when a decision is due.
 * Returns { distance in tiles or -1, count }.
 */
auto ambient_horde_presence() -> std::pair<int, int>;

} // namespace sfx
