#include "sound_ambience.h"

#include <algorithm>
#include <cstdlib>

#include "calendar.h"
#include "character.h"
#include "coordinates.h"
#include "game.h"
#include "options.h"
#include "overmap/overmapbuffer.h"
#include "sounds.h"
#include "weather/weather.h"

namespace sfx
{

namespace
{
// A light breeze is not worth a separate loop; this is the speed at which wind
// becomes audible over the other beds.
constexpr int wind_audible_windspeed = 10;
// City rumble is audible up to this many submaps outside the city bounds.
constexpr int city_audible_distance = 10;
// Monster sounds already carry BN's distance attenuation.  The horde bed is a
// low rumble under them and stops at this range rather than guessing further.
constexpr int horde_audible_range = 40;

bool ambient_options_cached = false;
bool cached_master_enabled = false;
std::array<bool, ambient_bed_count> cached_enabled_beds{};

auto bed_gain( ambient_bed bed, const ambient_snapshot &snapshot ) -> int
{
    switch( bed ) {
        case ambient_bed::wind:
            return std::clamp( 40 + snapshot.windspeed * 2, 40, 128 );
        case ambient_bed::city:
            if( snapshot.city_distance < 0 ) {
                return 0;
            }
            return std::clamp( 120 - snapshot.city_distance * 6, 40, 120 );
        case ambient_bed::horde:
            if( snapshot.horde_distance < 0 || snapshot.horde_count <= 0 ) {
                return 0;
            }
            // Closer and more creatures both raise the bed, capped at full gain.
            return std::clamp( 128 - snapshot.horde_distance * 2 +
                               std::min( snapshot.horde_count, 10 ) * 2, 40, 128 );
        case ambient_bed::indoors:
            return 90;
        default:
            return 100;
    }
}
} // namespace

auto ambient_bed_name( const ambient_bed bed ) -> const char *
{
    switch( bed ) {
        case ambient_bed::outdoors_day:
            return "outdoors_day";
        case ambient_bed::outdoors_night:
            return "outdoors_night";
        case ambient_bed::underground:
            return "underground";
        case ambient_bed::indoors:
            return "indoors";
        case ambient_bed::indoors_rain:
            return "indoors_rain";
        case ambient_bed::weather_drizzle:
            return "weather_drizzle";
        case ambient_bed::weather_rain:
            return "weather_rain";
        case ambient_bed::weather_thunder:
            return "weather_thunder";
        case ambient_bed::weather_flurries:
            return "weather_flurries";
        case ambient_bed::weather_snowstorm:
            return "weather_snowstorm";
        case ambient_bed::weather_snow:
            return "weather_snow";
        case ambient_bed::wind:
            return "wind";
        case ambient_bed::city:
            return "city";
        case ambient_bed::horde:
            return "horde";
        case ambient_bed::_LAST:
            break;
    }
    return "unknown";
}

auto ambient_decision_due( const bool snapshot_changed, const time_point &now,
                           const time_point &next_decision, const bool forced ) -> bool
{
    return forced || snapshot_changed || now >= next_decision;
}

auto evaluate_ambient( const ambient_snapshot &snapshot ) -> ambient_decision
{
    ambient_decision decision;

    if( !snapshot.master_enabled || snapshot.deaf || snapshot.sleeping ) {
        return decision;
    }

    const auto want = [&]( const ambient_bed bed ) {
        const int index = static_cast<int>( bed );
        if( snapshot.enabled_beds[index] ) {
            const int gain = bed_gain( bed, snapshot );
            if( gain > 0 ) {
                decision.wanted[index] = true;
                decision.gain[index] = gain;
            }
        }
    };

    // A cave is its own space: weather outside and time of day do not leak in.
    if( snapshot.underground ) {
        want( ambient_bed::underground );
        return decision;
    }

    // Shelter blocks the outdoor beds but adds an indoor rain layer so rain
    // remains legible without sounding like it is falling on the player.
    if( snapshot.sheltered ) {
        want( ambient_bed::indoors );
        if( snapshot.rains ) {
            want( ambient_bed::indoors_rain );
        }
        // Distant city noise is not blocked by a roof, only by distance.
        if( snapshot.city_distance >= 0 && snapshot.city_distance <= city_audible_distance ) {
            want( ambient_bed::city );
        }
        if( snapshot.horde_distance >= 0 && snapshot.horde_distance <= horde_audible_range &&
            snapshot.horde_count > 0 ) {
            want( ambient_bed::horde );
        }
        return decision;
    }

    want( snapshot.night ? ambient_bed::outdoors_night : ambient_bed::outdoors_day );

    switch( snapshot.weather ) {
        case weather_sound_category::drizzle:
            want( ambient_bed::weather_drizzle );
            break;
        case weather_sound_category::rainy:
            want( ambient_bed::weather_rain );
            break;
        case weather_sound_category::thunder:
            want( ambient_bed::weather_thunder );
            break;
        case weather_sound_category::flurries:
            want( ambient_bed::weather_flurries );
            break;
        case weather_sound_category::snowstorm:
            want( ambient_bed::weather_snowstorm );
            break;
        case weather_sound_category::snow:
            want( ambient_bed::weather_snow );
            break;
        case weather_sound_category::silent:
        case weather_sound_category::last:
            break;
    }

    if( snapshot.windspeed >= wind_audible_windspeed ) {
        want( ambient_bed::wind );
    }
    if( snapshot.city_distance >= 0 && snapshot.city_distance <= city_audible_distance ) {
        want( ambient_bed::city );
    }
    if( snapshot.horde_distance >= 0 && snapshot.horde_distance <= horde_audible_range &&
        snapshot.horde_count > 0 ) {
        want( ambient_bed::horde );
    }

    return decision;
}

auto diff_ambient( const ambient_decision &decision,
                   const std::array<bool, ambient_bed_count> &playing )
-> std::array<ambient_transition, ambient_bed_count>
{
    std::array<ambient_transition, ambient_bed_count> result{};
    for( int i = 0; i < ambient_bed_count; ++i ) {
        const bool wanted = decision.wanted[i] && decision.gain[i] > 0;
        if( wanted && !playing[i] ) {
            result[i] = ambient_transition::start;
        } else if( !wanted && playing[i] ) {
            result[i] = ambient_transition::stop;
        } else {
            result[i] = ambient_transition::keep;
        }
    }
    return result;
}

void refresh_ambient_options()
{
    cached_master_enabled = get_option<bool>( "SOUND_ENABLED" ) &&
                            get_option<bool>( "AMBIENCE_ENABLED" );
    cached_enabled_beds.fill( false );
    cached_enabled_beds[static_cast<int>( ambient_bed::outdoors_day )] =
        get_option<bool>( "AMBIENCE_TIME_OF_DAY" );
    cached_enabled_beds[static_cast<int>( ambient_bed::outdoors_night )] =
        get_option<bool>( "AMBIENCE_TIME_OF_DAY" );
    cached_enabled_beds[static_cast<int>( ambient_bed::underground )] =
        get_option<bool>( "AMBIENCE_UNDERGROUND" );
    cached_enabled_beds[static_cast<int>( ambient_bed::indoors )] =
        get_option<bool>( "AMBIENCE_INDOORS" );
    cached_enabled_beds[static_cast<int>( ambient_bed::indoors_rain )] =
        get_option<bool>( "AMBIENCE_INDOORS" );
    for( const ambient_bed bed : {
             ambient_bed::weather_drizzle, ambient_bed::weather_rain,
             ambient_bed::weather_thunder, ambient_bed::weather_flurries,
             ambient_bed::weather_snowstorm, ambient_bed::weather_snow
         } ) {
        cached_enabled_beds[static_cast<int>( bed )] = get_option<bool>( "AMBIENCE_WEATHER" );
    }
    cached_enabled_beds[static_cast<int>( ambient_bed::wind )] =
        get_option<bool>( "AMBIENCE_WIND" );
    cached_enabled_beds[static_cast<int>( ambient_bed::city )] =
        get_option<bool>( "AMBIENCE_CITY" );
    cached_enabled_beds[static_cast<int>( ambient_bed::horde )] =
        get_option<bool>( "AMBIENCE_HORDE" );
    ambient_options_cached = true;
}

auto make_ambient_snapshot() -> ambient_snapshot
{
    if( !ambient_options_cached ) {
        refresh_ambient_options();
    }

    ambient_snapshot snapshot;
    if( g == nullptr ) {
        return snapshot;
    }

    const Character &player_character = get_player_character();
    const tripoint_bub_ms pos = player_character.bub_pos();

    snapshot.master_enabled = cached_master_enabled;
    snapshot.enabled_beds = cached_enabled_beds;
    snapshot.night = is_night( calendar::turn );
    snapshot.underground = pos.z() < 0;
    snapshot.sheltered = g->is_sheltered( pos );
    snapshot.deaf = player_character.is_deaf();
    snapshot.sleeping = player_character.in_sleep_state();
    snapshot.windspeed = get_weather().windspeed;

    const weather_type_id &weather_id = get_weather().weather_id;
    if( weather_id.is_valid() ) {
        const weather_type &weather = weather_id.obj();
        snapshot.weather = weather.sound_category;
        snapshot.rains = weather.rains && weather.precip != precip_class::very_light;
    }

    return snapshot;
}

auto ambient_city_distance() -> int
{
    if( g == nullptr ) {
        return -1;
    }

    const Character &player_character = get_player_character();
    const city_reference city = get_overmapbuffer( player_character.get_dimension() )
                                .closest_city( project_to<coords::sm>( player_character.abs_pos() ) );
    if( !city ) {
        return -1;
    }
    // Negative means inside the city bounds; the cue is strongest there.
    return std::max( 0, city.get_distance_from_bounds() );
}

auto ambient_horde_presence() -> std::pair<int, int>
{
    if( g == nullptr ) {
        return { -1, 0 };
    }

    const tripoint_bub_ms pos = get_player_character().bub_pos();
    // Aged player markers, not the raw sound cache: stale entries and sounds the
    // player never heard must not keep the bed running.
    const auto monster_sounds = sounds::get_heard_monster_sounds( 2 );
    int nearest = -1;
    int count = 0;
    for( const tripoint_bub_ms &origin : monster_sounds ) {
        const int distance = std::max( { std::abs( origin.x() - pos.x() ),
                                         std::abs( origin.y() - pos.y() ),
                                         std::abs( origin.z() - pos.z() )
                                       } );
        if( distance > horde_audible_range ) {
            continue;
        }
        ++count;
        if( nearest < 0 || distance < nearest ) {
            nearest = distance;
        }
    }
    return { count > 0 ? nearest : -1, count };
}

} // namespace sfx
