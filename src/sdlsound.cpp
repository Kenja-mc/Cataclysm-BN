#if defined(SDL_SOUND)

#include "sdlsound.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <SDL3_mixer/SDL_mixer.h>

#include "cached_options.h"
#include "debug.h"
#include "enum_conversions.h"
#include "init.h"
#include "json.h"
#include "messages.h"
#include "options.h"
#include "path_info.h"
#include "rng.h"
#include "sdl_wrappers.h"
#include "sounds.h"
#include "units_angle.h"

#define dbg(x) DebugLogFL((x),DC::SDL)

// ── Types ──────────────────────────────────────────────────────────────────────

using id_and_variant = std::pair<std::string, std::string>;

struct sound_effect_resource {
    std::string path;
    struct deleter {
        auto operator()( MIX_Audio *a ) const -> void {
            MIX_DestroyAudio( a );
        }
    };
    std::unique_ptr<MIX_Audio, deleter> audio;
};

struct sound_effect {
    int volume;
    int resource_id;
};

struct sfx_resources_t {
    std::vector<sound_effect_resource> resource;
    std::map<id_and_variant, std::vector<sound_effect>> sound_effects;
};

struct music_playlist {
    struct entry {
        std::string file;
        int volume;
    };
    std::vector<entry> entries;
    bool shuffle;
    music_playlist() : shuffle( false ) {}
};

// ── Volume helpers ─────────────────────────────────────────────────────────────
// Game audio volumes use integers in [0, 128]; SDL3_mixer uses float gain: 0.0–1.0.

static constexpr auto volume_to_gain( const int volume ) -> float
{
    return static_cast<float>( volume ) / 128.0f;
}

// MIX_StopTrack takes a fade duration in sample frames (44100 Hz).
// MIX_StopTag/MIX_StopAllTracks take milliseconds.
static constexpr auto ms_to_frames( const int ms ) -> Sint64
{
    return static_cast<Sint64>( ms ) * 44100 / 1000;
}

// ── String tags ───────────────────────────────────────────────────────────────
// SDL3_mixer uses string-based tags for grouping tracks.

static constexpr const char *TAG_ALL_SFX    = "cbn.all_sfx";
static constexpr const char *TAG_TIME_OF_DAY = "cbn.time_of_day";
static constexpr const char *TAG_WEATHER    = "cbn.weather";
static constexpr const char *TAG_CONTEXT    = "cbn.context_themes";
static constexpr const char *TAG_FATIGUE    = "cbn.fatigue";

static auto sfx_group_to_tag( const sfx::group group ) -> const char *
{
    switch( group ) {
        case sfx::group::time_of_day:
            return TAG_TIME_OF_DAY;
        case sfx::group::weather:
            return TAG_WEATHER;
        case sfx::group::context_themes:
            return TAG_CONTEXT;
        case sfx::group::fatigue:
            return TAG_FATIGUE;
        default:
            return nullptr;
    }
}

// ── Global state ──────────────────────────────────────────────────────────────

static MIX_Mixer *g_mixer = nullptr;

// Dedicated persistent track for music playback
static MIX_Track *music_track           = nullptr;
static MIX_Audio *current_music_audio   = nullptr;
static int current_music_track_volume   = 0;

static std::string current_playlist;
static size_t current_playlist_at       = 0;
static size_t absolute_playlist_at      = 0;
static std::vector<std::size_t> playlist_indexes;
static bool sound_init_success          = false;
static std::map<std::string, music_playlist> playlists;
static std::string current_soundpack_path;

// Persistent tracks for reserved/named channels (sfx::channel enum)
static constexpr int MAX_CHANNEL_COUNT = static_cast<int>( sfx::channel::MAX_CHANNEL );
static std::array<MIX_Track *, MAX_CHANNEL_COUNT> channel_tracks{};

// Pre-allocated pool for fire-and-forget one-shot effects (channel::any).
// Tracks are reused once they finish playing.
static constexpr int TEMP_TRACK_POOL_SIZE = 64;
static std::array<MIX_Track *, TEMP_TRACK_POOL_SIZE> temp_tracks{};

// One slot per ambient bed.  `active` is bookkeeping, not proof of playback:
// channel::any fades (sleep, deafness) can stop the track behind our back.
struct ambient_bed_runtime {
    bool active = false;
    bool missing = false;
    std::string id;
    std::string variant;
    int file_volume = 0; // sound_effect::volume from JSON
    int bed_volume = 0;  // decision gain, 0..128
};
static std::array<ambient_bed_runtime, sfx::ambient_bed_count> ambient_bed_states;

// Ambient loops are cached compressed and decoded on the fly.  Unlike the
// one-shot cache they are not predecoded per play.
static std::map<std::string, sound_effect_resource> ambient_audio_cache;

// Ambience ducking under important cues.  Each bed's planned gain is scaled,
// so no track restarts; the deadline is checked when the game next updates.
static constexpr float ambience_duck_gain = 0.35f;
static float ambience_duck_factor = 1.0f;
static std::chrono::steady_clock::time_point ambience_duck_until{};

static std::unordered_map<std::string, int> unique_paths;
static sfx_resources_t sfx_resources;
static std::vector<id_and_variant> sfx_preload;
static std::map<std::string, std::chrono::steady_clock::time_point> played_sound_time_map;
static std::map<int, double> sound_durations;

bool sounds::sound_enabled = false;

// ── Internal helpers ───────────────────────────────────────────────────────────

static inline auto check_sound( const int volume = 1 ) -> bool
{
    return sound_init_success && sounds::sound_enabled && volume > 0;
}

// Returns a free (idle) track from the temp pool, or nullptr if all are busy.
static auto get_free_temp_track() -> MIX_Track *
{
    for( auto *t : temp_tracks ) {
        if( t && !MIX_TrackPlaying( t ) ) {
            return t;
        }
    }
    return nullptr;
}

// ── Initialization / Shutdown ─────────────────────────────────────────────────

auto init_sound() -> bool
{
    if( sound_init_success ) {
    return true;
}

if( !MIX_Init() ) {
        dbg( DL::Error ) << "MIX_Init failed: " << SDL_GetError();
        return false;
    }

    const char *driver = SDL_GetCurrentAudioDriver();
    DebugLog( DL::Info, DC::Main ) << "Active audio driver: " << ( driver ? driver : "(none)" );

    SDL_AudioSpec spec = {};
    spec.format   = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq     = 44100;

    g_mixer = MIX_CreateMixerDevice( SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec );
    if( !g_mixer ) {
    dbg( DL::Error ) << "MIX_CreateMixerDevice failed: " << SDL_GetError();
        MIX_Quit();
        return false;
    }

    // Persistent tracks for each named/reserved channel
    for( int i = 0; i < MAX_CHANNEL_COUNT; ++i ) {
    channel_tracks[i] = MIX_CreateTrack( g_mixer );
    }

    // Fire-and-forget pool
    for( int i = 0; i < TEMP_TRACK_POOL_SIZE; ++i ) {
    temp_tracks[i] = MIX_CreateTrack( g_mixer );
    }

    music_track = MIX_CreateTrack( g_mixer );

    // ── String-tag grouping ──────────────────────────────────────────────────

    using ch = sfx::channel;

    // All SFX (everything except music) — used by fade_audio_channel(any)
    for( int i = 0; i < MAX_CHANNEL_COUNT; ++i ) {
    MIX_TagTrack( channel_tracks[i], TAG_ALL_SFX );
    }
for( auto *t : temp_tracks ) {
    MIX_TagTrack( t, TAG_ALL_SFX );
    }

    // Mirrors original: Mix_GroupChannels(daytime_outdoors_env, nighttime_outdoors_env, time_of_day)
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::daytime_outdoors_env )],   TAG_TIME_OF_DAY );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::nighttime_outdoors_env )], TAG_TIME_OF_DAY );

    // Mirrors original: Mix_GroupChannels(underground_env, outdoor_blizzard, weather)
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::underground_env )],           TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::indoors_env )],               TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::indoors_rain_env )],          TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::outdoors_snow_env )],         TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::outdoors_flurry_env )],       TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::outdoors_thunderstorm_env )], TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::outdoors_rain_env )],         TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::outdoors_drizzle_env )],      TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::outdoor_blizzard )],          TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::ambient_wind )],              TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::ambient_city )],              TAG_WEATHER );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::ambient_horde )],             TAG_WEATHER );

    // Mirrors original: Mix_GroupChannels(danger_extreme_theme, danger_low_theme, context_themes)
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::danger_extreme_theme )], TAG_CONTEXT );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::danger_high_theme )],    TAG_CONTEXT );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::danger_medium_theme )],  TAG_CONTEXT );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::danger_low_theme )],     TAG_CONTEXT );

    // Mirrors original: Mix_GroupChannels(stamina_75, stamina_35, fatigue)
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::stamina_75 )], TAG_FATIGUE );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::stamina_50 )], TAG_FATIGUE );
    MIX_TagTrack( channel_tracks[static_cast<int>( ch::stamina_35 )], TAG_FATIGUE );

    DebugLog( DL::Info, DC::Main ) << "SDL3_mixer initialized successfully";
    sound_init_success = true;
    return true;
}

auto shutdown_sound() -> void
{
    sfx_resources.resource.clear();
    sfx_resources.sound_effects.clear();
    ambient_audio_cache.clear();
    ambient_bed_states.fill( ambient_bed_runtime{} );
    ambience_duck_until = {};
    ambience_duck_factor = 1.0f;
    playlists.clear();

    if( !sound_init_success ) {
    return;
}
sound_init_success = false;

if( g_mixer ) {
    MIX_StopAllTracks( g_mixer, 0 );

        if( current_music_audio ) {
            MIX_DestroyAudio( current_music_audio );
            current_music_audio = nullptr;
        }

        // Destroy tracks before the mixer
        if( music_track ) {
            MIX_DestroyTrack( music_track );
            music_track = nullptr;
        }
        for( auto *t : channel_tracks ) {
            if( t ) {
                MIX_DestroyTrack( t );
            }
        }
        channel_tracks.fill( nullptr );
        for( auto *t : temp_tracks ) {
            if( t ) {
                MIX_DestroyTrack( t );
            }
        }
        temp_tracks.fill( nullptr );

        MIX_DestroyMixer( g_mixer );
        g_mixer = nullptr;
    }

    MIX_Quit();
}

// ── Music ─────────────────────────────────────────────────────────────────────

void musicFinished();

// MIX_TrackStoppedCallback signature: userdata first, then track.
static auto music_stopped_cb( void * /*userdata*/, MIX_Track * /*track*/ ) -> void
{
    if( current_music_audio ) {
    MIX_DestroyAudio( current_music_audio );
        current_music_audio = nullptr;
    }
    musicFinished();
}

static auto play_music_file( const std::string &filename, const int volume ) -> void
{
    if( test_mode || !get_option<bool>( "MUSIC_ENABLED" ) ) {
    return;
}
current_music_track_volume = 0;

if( !check_sound( volume ) ) {
    return;
}

const std::string path = current_soundpack_path + "/" + filename;
// Music is streamed (predecode=false) to avoid loading large files into RAM.
auto *audio = MIX_LoadAudio( g_mixer, path.c_str(), false );
if( !audio ) {
    dbg( DL::Error ) << "Failed to load music file " << path << ": " << SDL_GetError();
        return;
    }

    MIX_SetTrackGain( music_track,
                      volume_to_gain( volume * get_option<int>( "MUSIC_VOLUME" ) / 100 ) );
    MIX_SetTrackStoppedCallback( music_track, music_stopped_cb, nullptr );
    MIX_SetTrackAudio( music_track, audio );
    MIX_SetTrackLoops( music_track, 0 );

    if( !MIX_PlayTrack( music_track, 0 ) ) {
    dbg( DL::Error ) << "Starting playlist " << path << " failed: " << SDL_GetError();
        MIX_DestroyAudio( audio );
        return;
    }

    current_music_audio        = audio;
    current_music_track_volume = volume;
}

void musicFinished()
{
    if( test_mode ) {
        return;
    }

    const auto iter = playlists.find( current_playlist );
    if( iter == playlists.end() ) {
        return;
    }
    const music_playlist &list = iter->second;
    if( list.entries.empty() ) {
        return;
    }

    absolute_playlist_at++;
    if( absolute_playlist_at >= list.entries.size() ) {
        absolute_playlist_at = 0;
    }

    current_playlist_at = playlist_indexes.at( absolute_playlist_at );
    const music_playlist::entry &next = list.entries[current_playlist_at];
    play_music_file( next.file, next.volume );
}

auto play_music( const std::string &playlist ) -> void
{
    if( !get_option<bool>( "MUSIC_ENABLED" ) ) {
    return;
}

const auto iter = playlists.find( playlist );
if( iter == playlists.end() ) {
    return;
}
const music_playlist &list = iter->second;
if( list.entries.empty() ) {
    return;
}
if( playlist == current_playlist ) {
    return;
}

for( size_t i = 0; i < list.entries.size(); i++ ) {
    playlist_indexes.push_back( i );
    }
    if( list.shuffle ) {
    // NOLINTNEXTLINE(cata-determinism)
    static auto eng = cata_default_random_engine(
                          std::chrono::system_clock::now().time_since_epoch().count() );
        std::shuffle( playlist_indexes.begin(), playlist_indexes.end(), eng );
    }

    current_playlist    = playlist;
    current_playlist_at = playlist_indexes.at( absolute_playlist_at );
    const music_playlist::entry &next = list.entries[current_playlist_at];
    play_music_file( next.file, next.volume );
}

auto stop_music() -> void
{
    if( test_mode ) {
    return;
}
if( music_track ) {
    // Clear callback before stopping so musicFinished() does not queue the next song
    MIX_SetTrackStoppedCallback( music_track, nullptr, nullptr );
        MIX_StopTrack( music_track, 0 );
    }
    if( current_music_audio ) {
    MIX_DestroyAudio( current_music_audio );
        current_music_audio = nullptr;
    }
    current_playlist.clear();
    current_playlist_at  = 0;
    absolute_playlist_at = 0;
}

namespace
{
void refresh_ambient_bed_gains();
void stop_all_ambient_beds( int fade_out_duration );
} // namespace

auto update_volumes() -> void
{
    if( test_mode ) {
    return;
}
sounds::sound_enabled = get_option<bool>( "SOUND_ENABLED" );
if( !sounds::sound_enabled ) {
    stop_music();
    stop_all_ambient_beds( 0 );
    sfx::ambient_options_changed();
    return;
}

    if( !get_option<bool>( "MUSIC_ENABLED" ) ) {
        stop_music();
    } else {
        if( music_track && MIX_TrackPlaying( music_track ) ) {
            MIX_SetTrackGain( music_track,
                              volume_to_gain(
                                  current_music_track_volume * get_option<int>( "MUSIC_VOLUME" ) / 100 ) );
        }
        play_music( "title" );
    }

    if( !sounds::sound_enabled || !get_option<bool>( "AMBIENCE_ENABLED" ) ) {
        stop_all_ambient_beds( 0 );
    } else {
        // Volume changes must not restart the loops; only the gain changes.
        refresh_ambient_bed_gains();
    }
    // Bed toggles change the snapshot, so force the next decision now instead
    // of waiting for the minute gate.
    sfx::ambient_options_changed();
}

// ── SFX resource management ───────────────────────────────────────────────────

static auto get_sfx_resource( const int resource_id ) -> MIX_Audio *
{
    sound_effect_resource &resource = sfx_resources.resource[resource_id];
    if( !resource.audio ) {
        const std::string path = current_soundpack_path + "/" + resource.path;
        // SFX are predecoded for low-latency playback.
        resource.audio.reset( MIX_LoadAudio( g_mixer, path.c_str(), true ) );
        if( !resource.audio ) {
            debugmsg( "Failed to load sfx audio file %s: %s", path.c_str(), SDL_GetError() );
        }
    }
    return resource.audio.get();
}

static auto add_sfx_path( const std::string &path ) -> int
{
    const auto find_result = unique_paths.find( path );
    if( find_result != unique_paths.end() ) {
        return find_result->second;
    }
    const int result = sfx_resources.resource.size();
    sound_effect_resource new_resource;
    new_resource.path = path;
    sfx_resources.resource.push_back( std::move( new_resource ) );
    unique_paths[path] = result;
    return result;
}

// ── sfx:: JSON loading ────────────────────────────────────────────────────────

auto sfx::load_sound_effects( const JsonObject &jsobj ) -> void
{
    if( !sound_init_success ) {
    return;
}
const id_and_variant key( jsobj.get_string( "id" ), jsobj.get_string( "variant", "default" ) );
    const int volume = jsobj.get_int( "volume", 100 );
    auto &effects = sfx_resources.sound_effects[key];

for( const std::string file : jsobj.get_array( "files" ) ) {
        sound_effect new_sound_effect;
        new_sound_effect.volume      = volume;
        new_sound_effect.resource_id = add_sfx_path( file );
        effects.push_back( new_sound_effect );
    }
}

auto sfx::load_sound_effect_preload( const JsonObject &jsobj ) -> void
{
    if( !sound_init_success ) {
    return;
}
for( JsonObject aobj : jsobj.get_array( "preload" ) ) {
        const id_and_variant preload_key( aobj.get_string( "id" ),
                                          aobj.get_string( "variant", "default" ) );
        sfx_preload.push_back( preload_key );
    }
}

auto sfx::load_playlist( const JsonObject &jsobj ) -> void
{
    if( !sound_init_success ) {
    return;
}
for( JsonObject playlist : jsobj.get_array( "playlists" ) ) {
        const std::string playlist_id = playlist.get_string( "id" );
        music_playlist playlist_to_load;
        playlist_to_load.shuffle = playlist.get_bool( "shuffle", false );
        for( JsonObject entry : playlist.get_array( "files" ) ) {
            const music_playlist::entry e{ entry.get_string( "file" ), entry.get_int( "volume" ) };
            playlist_to_load.entries.push_back( e );
        }
        playlists[playlist_id] = std::move( playlist_to_load );
    }
}

// ── Effect lookup ─────────────────────────────────────────────────────────────

static auto find_random_effect( const id_and_variant &id_variants_pair ) -> const sound_effect *
{
    const auto iter = sfx_resources.sound_effects.find( id_variants_pair );
    if( iter == sfx_resources.sound_effects.end() ) {
        return nullptr;
    }
    return &random_entry_ref( iter->second );
}

static auto find_random_effect( const std::string &id,
                                const std::string &variant ) -> const sound_effect *
{
    const sound_effect *eff = find_random_effect( id_and_variant( id, variant ) );
    if( eff != nullptr ) {
        return eff;
    }
    return find_random_effect( id_and_variant( id, "default" ) );
}

// Loops must not borrow environment/default: that makes every bed identical.
static auto find_random_effect_exact( const std::string &id,
                                      const std::string &variant ) -> const sound_effect *
{
    return find_random_effect( id_and_variant( id, variant ) );
}

auto sfx::has_variant_sound( const std::string &id, const std::string &variant ) -> bool
{
    return find_random_effect( id, variant ) != nullptr;
}

bool valid_last_time_played( MIX_Audio *audio, const int res_id, const std::string &variant )
{
    double sound_duration;
    if( !sound_durations.contains( res_id ) ) {
        sound_duration = static_cast<double>( MIX_AudioFramesToMS( audio,
            MIX_GetAudioDuration( audio ) ) ) / 1000; // Conversion from MS
        sound_durations[res_id] = sound_duration;
    } else {
        sound_duration = sound_durations[res_id];
    }

    const auto now = std::chrono::steady_clock::now();

    if( const auto it = played_sound_time_map.find( variant ); it != played_sound_time_map.end() ) {
        if( const auto delta = std::chrono::duration_cast<std::chrono::duration<double>>
                               ( now - it->second ).count(); delta < sound_duration ) {
            return false; // Dont overplay sounds
        }
    }
    played_sound_time_map[variant] = now;
    return true;
}

// ── Playback ──────────────────────────────────────────────────────────────────

// NOTE: Pitch shift is not supported. MIX_Audio is opaque — raw PCM buffer access
// is unavailable. Sounds play at their natural pitch. Future work could use
// SDL_AudioStream sample-rate conversion if pitch variation is required.

auto sfx::play_variant_sound( const std::string &id, const std::string &variant,
                              const int volume, const bool stacks ) -> void
{
    if( test_mode ) {
    return;
}
add_msg( m_debug, "sound id: %s, variant: %s, volume: %d ", id, variant, volume );
if( !check_sound( volume ) ) {
        return;
    }

    const sound_effect *eff = find_random_effect( id, variant );
    if( eff == nullptr ) {
    eff = find_random_effect( id, "default" );
        if( eff == nullptr ) {
            return;
        }
    }

    const auto res_id = eff->resource_id;
    auto *audio = get_sfx_resource( res_id );
    if( !stacks && !valid_last_time_played( audio, res_id, id + "_" + variant ) ) {
        return;
    }

    if( !audio ) {
    return;
}

auto *track = get_free_temp_track();
if( !track ) {
    dbg( DL::Warn ) << "No free track for sound effect: " << id;
        return;
    }

    const int vol = eff->volume * get_option<int>( "SOUND_EFFECT_VOLUME" ) * volume / ( 100 * 100 );
    MIX_SetTrackGain( track, volume_to_gain( vol ) );
    MIX_SetTrackAudio( track, audio );
    MIX_SetTrackLoops( track, 0 );
    if( !MIX_PlayTrack( track, 0 ) ) {
        dbg( DL::Warn ) << "Failed to play sound effect: " << SDL_GetError();
    }
}

auto sfx::play_variant_sound( const std::string &id, const std::string &variant, const int volume,
                              const units::angle angle,
                              double /*pitch_min*/, double /*pitch_max*/, const bool stacks ) -> void
{
    if( test_mode ) {
    return;
}
add_msg( m_debug, "sound id: %s, variant: %s, volume: %d ", id, variant, volume );
if( !check_sound( volume ) ) {
        return;
    }

    const sound_effect *eff = find_random_effect( id, variant );
    if( eff == nullptr ) {
    return;
}

const auto res_id = eff->resource_id;
auto *audio = get_sfx_resource( res_id );
if( !stacks && !valid_last_time_played( audio, res_id, id + "_" + variant ) ) {
        return;
    }

    auto *track = get_free_temp_track();
    if( !track ) {
    dbg( DL::Warn ) << "No free track for sound effect: " << id;
        return;
    }

    const int vol = eff->volume * get_option<int>( "SOUND_EFFECT_VOLUME" ) * volume / ( 100 * 100 );
    MIX_SetTrackGain( track, volume_to_gain( vol ) );

    const float angle_rad = static_cast<float>( to_degrees( angle ) ) * SDL_PI_F / 180.0f;
    const MIX_Point3D pos = { SDL_sinf( angle_rad ), 0.0f, SDL_cosf( angle_rad ) };
    MIX_SetTrack3DPosition( track, &pos );

    MIX_SetTrackAudio( track, audio );
    MIX_SetTrackLoops( track, 0 );
    if( !MIX_PlayTrack( track, 0 ) ) {
        dbg( DL::Debug ) << "Failed to play sound effect { id: " << id
                         << ", variant: " << variant << " }: " << SDL_GetError();
    }
}

auto sfx::play_ambient_variant_sound( const std::string &id, const std::string &variant,
                                      const int volume, const channel channel,
                                      const int fade_in_duration,
                                      double /*pitch*/, const int loops ) -> void
{
    if( test_mode ) {
    return;
}
if( !check_sound( volume ) ) {
        return;
    }

    const int ch = static_cast<int>( channel );
    if( ch < 0 || ch >= MAX_CHANNEL_COUNT ) {
    return;
}
if( is_channel_playing( channel ) ) {
        return;
    }

    const sound_effect *eff = find_random_effect( id, variant );
    if( eff == nullptr ) {
    return;
}

const auto res_id = eff->resource_id;
auto *audio = get_sfx_resource( res_id );
if( !audio ) {
        return;
    }

    auto *track = channel_tracks[ch];
    // Named loops are driven by game state, not by overplay suppression.  The
    // ambient beds have their own slider; this path is effects (engines,
    // danger themes, activities, deafness tones).
    const int vol = eff->volume * get_option<int>( "SOUND_EFFECT_VOLUME" ) * volume / ( 100 * 100 );
    MIX_SetTrackGain( track, volume_to_gain( std::clamp( vol, 0, 128 ) ) );
    MIX_SetTrackAudio( track, audio );

    const auto props = SDL_CreateProperties();
    if( !props ) {
    dbg( DL::Debug ) << "Failed to create ambient play properties { id: " << id
                         << ", variant: " << variant << " }: " << SDL_GetError();
        return;
    }
    SDL_SetNumberProperty( props, MIX_PROP_PLAY_LOOPS_NUMBER, loops );
    if( fade_in_duration > 0 ) {
    SDL_SetNumberProperty( props, MIX_PROP_PLAY_FADE_IN_FRAMES_NUMBER,
                           ms_to_frames( fade_in_duration ) );
    }

    if( !MIX_PlayTrack( track, props ) ) {
        dbg( DL::Debug ) << "Failed to play ambient sound { id: " << id
                         << ", variant: " << variant << " }: " << SDL_GetError();
        SDL_DestroyProperties( props );
        return;
    }

    SDL_DestroyProperties( props );
}

// ── Ambient beds ──────────────────────────────────────────────────────────────

namespace
{
constexpr int ambient_fade_in_ms = 1000;
constexpr int ambient_fade_out_ms = 1000;

auto ambient_bed_gain( int file_volume, int bed_volume ) -> float;

auto ambient_bed_channel( const sfx::ambient_bed selected_bed ) -> sfx::channel
{
    using bed = sfx::ambient_bed;
    switch( selected_bed ) {
        case bed::outdoors_day:
            return sfx::channel::daytime_outdoors_env;
        case bed::outdoors_night:
            return sfx::channel::nighttime_outdoors_env;
        case bed::underground:
            return sfx::channel::underground_env;
        case bed::indoors:
            return sfx::channel::indoors_env;
        case bed::indoors_rain:
            return sfx::channel::indoors_rain_env;
        case bed::weather_drizzle:
            return sfx::channel::outdoors_drizzle_env;
        case bed::weather_rain:
            return sfx::channel::outdoors_rain_env;
        case bed::weather_thunder:
            return sfx::channel::outdoors_thunderstorm_env;
        case bed::weather_flurries:
            return sfx::channel::outdoors_flurry_env;
        case bed::weather_snowstorm:
            return sfx::channel::outdoor_blizzard;
        case bed::weather_snow:
            return sfx::channel::outdoors_snow_env;
        case bed::wind:
            return sfx::channel::ambient_wind;
        case bed::city:
            return sfx::channel::ambient_city;
        case bed::horde:
            return sfx::channel::ambient_horde;
        case bed::_LAST:
            break;
    }
    return sfx::channel::any;
}

auto ambient_bed_sound( const sfx::ambient_bed selected_bed ) -> id_and_variant
{
    using bed = sfx::ambient_bed;
    switch( selected_bed ) {
        case bed::outdoors_day:
            return { "environment", "daytime" };
        case bed::outdoors_night:
            return { "environment", "nighttime" };
        case bed::underground:
            return { "environment", "underground" };
        case bed::indoors:
            return { "environment", "indoors" };
        case bed::indoors_rain:
            return { "environment", "indoors_rain" };
        case bed::weather_drizzle:
            return { "environment", "WEATHER_DRIZZLE" };
        case bed::weather_rain:
            return { "environment", "WEATHER_RAINY" };
        case bed::weather_thunder:
            return { "environment", "WEATHER_THUNDER" };
        case bed::weather_flurries:
            return { "environment", "WEATHER_FLURRIES" };
        case bed::weather_snowstorm:
            return { "environment", "WEATHER_SNOWSTORM" };
        case bed::weather_snow:
            return { "environment", "WEATHER_SNOW" };
        case bed::wind:
            return { "environment", "wind" };
        case bed::city:
            return { "environment", "city" };
        case bed::horde:
            return { "environment", "horde" };
        case bed::_LAST:
            break;
    }
    return {};
}

auto get_ambient_audio( const std::string &relative_path ) -> MIX_Audio *
{
    sound_effect_resource &resource = ambient_audio_cache[relative_path];
    if( !resource.audio ) {
        resource.path = relative_path;
        const std::string path = current_soundpack_path + "/" + relative_path;
        // Compressed in RAM, decoded on the fly for the loop.
        resource.audio.reset( MIX_LoadAudio( g_mixer, path.c_str(), false ) );
        if( !resource.audio ) {
            dbg( DL::Error ) << "Failed to load ambient loop " << path << ": " << SDL_GetError();
        }
    }
    return resource.audio.get();
}

auto apply_bed_gain( const sfx::ambient_bed bed ) -> void
{
    const ambient_bed_runtime &state = ambient_bed_states[static_cast<int>( bed )];
    if( !state.active ) {
        return;
    }
    MIX_Track *track = channel_tracks[static_cast<int>( ambient_bed_channel( bed ) )];
    if( track ) {
        MIX_SetTrackGain( track, ambient_bed_gain( state.file_volume, state.bed_volume ) );
    }
}

auto refresh_ambient_bed_gains() -> void
{
    for( int i = 0; i < sfx::ambient_bed_count; ++i ) {
        apply_bed_gain( static_cast<sfx::ambient_bed>( i ) );
    }
}

auto stop_all_ambient_beds( const int fade_out_duration ) -> void
{
    for( int i = 0; i < sfx::ambient_bed_count; ++i ) {
        const auto bed = static_cast<sfx::ambient_bed>( i );
        if( ambient_bed_states[i].active ) {
            sfx::stop_ambient_bed( bed, fade_out_duration );
        }
    }
}
auto ambient_bed_gain( const int file_volume, const int bed_volume ) -> float
{
    const int bed_gain = std::clamp( file_volume * bed_volume / 100, 0, 128 );
    const int mixed = std::clamp( bed_gain * get_option<int>( "AMBIENT_SOUND_VOLUME" ) / 100,
                                  0, 128 );
    // Ducking scales each bed's planned track gain.  Setting a shared tag gain
    // would instead assign an absolute value and could make a quiet bed louder.
    return volume_to_gain( mixed ) * ambience_duck_factor;
}
} // namespace

void sfx::duck_ambience( const int duration_ms )
{
    if( duration_ms <= 0 ) {
        return;
    }
    ambience_duck_factor = ambience_duck_gain;
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds( duration_ms );
    if( until > ambience_duck_until ) {
        ambience_duck_until = until;
    }
    refresh_ambient_bed_gains();
}

void sfx::update_ambient_ducking()
{
    if( ambience_duck_until == std::chrono::steady_clock::time_point{} ) {
        return;
    }
    if( std::chrono::steady_clock::now() >= ambience_duck_until ) {
        ambience_duck_factor = 1.0f;
        ambience_duck_until = {};
        refresh_ambient_bed_gains();
    }
}

auto sfx::play_ambient_bed( const ambient_bed bed, const std::string &id,
                            const std::string &variant, const int volume,
                            const int fade_in_duration, const int loops ) -> bool
{
    if( test_mode ) {
        return false;
    }
    const int index = static_cast<int>( bed );
    if( index < 0 || index >= ambient_bed_count ) {
        return false;
    }
    if( !check_sound( volume ) ) {
        return false;
    }

    ambient_bed_runtime &state = ambient_bed_states[index];
    state.id = id;
    state.variant = variant;

    const sound_effect *effect = find_random_effect_exact( id, variant );
    if( effect == nullptr ) {
        state.missing = true;
        DebugLog( DL::Info, DC::Main ) << "AMBIENT skip bed=" << ambient_bed_name( bed )
                                       << " reason=no_asset id=" << id << " variant=" << variant;
        flush_debug_log();
        return false;
    }

    MIX_Audio *audio = get_ambient_audio( sfx_resources.resource[effect->resource_id].path );
    if( audio == nullptr ) {
        state.missing = true;
        DebugLog( DL::Info, DC::Main ) << "AMBIENT skip bed=" << ambient_bed_name( bed )
                                       << " reason=no_asset id=" << id << " variant=" << variant;
        flush_debug_log();
        return false;
    }

    MIX_Track *track = channel_tracks[static_cast<int>( ambient_bed_channel( bed ) )];
    if( track == nullptr ) {
        return false;
    }

    state.file_volume = effect->volume;
    state.bed_volume = std::clamp( volume, 0, 128 );

    MIX_SetTrackGain( track, ambient_bed_gain( state.file_volume, state.bed_volume ) );
    MIX_SetTrackAudio( track, audio );

    const auto props = SDL_CreateProperties();
    if( !props ) {
        dbg( DL::Error ) << "Failed to create ambient bed properties for " << id << ": "
                         << SDL_GetError();
        return false;
    }
    SDL_SetNumberProperty( props, MIX_PROP_PLAY_LOOPS_NUMBER, loops );
    if( fade_in_duration > 0 ) {
        SDL_SetNumberProperty( props, MIX_PROP_PLAY_FADE_IN_FRAMES_NUMBER,
                               ms_to_frames( fade_in_duration ) );
    }

    const bool started = MIX_PlayTrack( track, props );
    SDL_DestroyProperties( props );
    if( !started ) {
        state.missing = true;
        DebugLog( DL::Info, DC::Main ) << "AMBIENT skip bed=" << ambient_bed_name( bed )
                                       << " reason=mixer id=" << id << " variant=" << variant
                                       << " error=" << SDL_GetError();
        flush_debug_log();
        return false;
    }

    state.active = true;
    state.missing = false;
    DebugLog( DL::Info, DC::Main ) << "AMBIENT start bed=" << ambient_bed_name( bed )
                                   << " channel="
                                   << io::enum_to_string( ambient_bed_channel( bed ) )
                                   << " id=" << id << " variant=" << variant
                                   << " gain=" << ambient_bed_gain( state.file_volume,
                                           state.bed_volume );
    flush_debug_log();
    return true;
}

void sfx::stop_ambient_bed( const ambient_bed bed, const int fade_out_duration )
{
    if( test_mode ) {
        return;
    }
    const int index = static_cast<int>( bed );
    if( index < 0 || index >= ambient_bed_count ) {
        return;
    }

    MIX_Track *track = channel_tracks[static_cast<int>( ambient_bed_channel( bed ) )];
    if( track ) {
        MIX_StopTrack( track, ms_to_frames( fade_out_duration ) );
    }

    ambient_bed_runtime &state = ambient_bed_states[index];
    if( state.active ) {
        DebugLog( DL::Info, DC::Main ) << "AMBIENT stop bed=" << ambient_bed_name( bed )
                                       << " fade_ms=" << fade_out_duration;
        flush_debug_log();
    }
    state.active = false;
    state.missing = false;
    state.id.clear();
    state.variant.clear();
}

void sfx::apply_ambient_decision( const ambient_decision &decision )
{
    if( test_mode ) {
        return;
    }

    std::array<id_and_variant, ambient_bed_count> sounds;
    std::array<bool, ambient_bed_count> playing{};
    for( int i = 0; i < ambient_bed_count; ++i ) {
        const auto bed = static_cast<ambient_bed>( i );
        sounds[i] = ambient_bed_sound( bed );
        const ambient_bed_runtime &state = ambient_bed_states[i];
        MIX_Track *track = channel_tracks[static_cast<int>( ambient_bed_channel( bed ) )];
        const bool same_sound = state.id == sounds[i].first && state.variant == sounds[i].second;
        // A track can be stopped behind our back by channel::any fades, so
        // bookkeeping alone is not enough to decide "keep".
        playing[i] = state.active && same_sound && track && MIX_TrackPlaying( track );
    }

    const auto transitions = diff_ambient( decision, playing );
    for( int i = 0; i < ambient_bed_count; ++i ) {
        const auto bed = static_cast<ambient_bed>( i );
        ambient_bed_runtime &state = ambient_bed_states[i];

        switch( transitions[i] ) {
            case ambient_transition::keep:
                if( decision.wanted[i] ) {
                    state.bed_volume = decision.gain[i];
                    apply_bed_gain( bed );
                } else if( state.active ) {
                    // No track left to fade, only stale bookkeeping.
                    stop_ambient_bed( bed, 0 );
                } else {
                    state.missing = false;
                }
                break;
            case ambient_transition::stop:
                stop_ambient_bed( bed, ambient_fade_out_ms );
                break;
            case ambient_transition::start:
                if( state.active ) {
                    stop_ambient_bed( bed, 0 );
                }
                if( state.missing && state.id == sounds[i].first &&
                    state.variant == sounds[i].second ) {
                    break;
                }
                play_ambient_bed( bed, sounds[i].first, sounds[i].second, decision.gain[i],
                                  ambient_fade_in_ms );
                break;
        }
    }
}

void sfx::reset_ambient_beds()
{
    stop_all_ambient_beds( 0 );
    for( auto &state : ambient_bed_states ) {
        state = ambient_bed_runtime{};
    }
}

// ── sfx:: channel management (moved from sounds.cpp to access channel_tracks) ──

auto sfx::fade_audio_group( const group group, const int duration ) -> void
{
    if( test_mode ) {
    return;
}
const char *tag = sfx_group_to_tag( group );
if( tag ) {
    MIX_StopTag( g_mixer, tag, static_cast<Sint64>( duration ) );
    }
}

auto sfx::fade_audio_channel( const channel channel, const int duration ) -> void
{
    if( test_mode ) {
    return;
}
if( channel == channel::any ) {
    MIX_StopTag( g_mixer, TAG_ALL_SFX, static_cast<Sint64>( duration ) );
        return;
    }
    const int idx = static_cast<int>( channel );
    if( channel_tracks[idx] ) {
        MIX_StopTrack( channel_tracks[idx], ms_to_frames( duration ) );
    }
}

auto sfx::is_channel_playing( const channel channel ) -> bool
{
    if( test_mode ) {
    return false;
}
if( channel == channel::any ) {
    return false;
}
const int idx = static_cast<int>( channel );
return channel_tracks[idx] && MIX_TrackPlaying( channel_tracks[idx] );
}

auto sfx::stop_sound_effect_fade( const channel channel, const int duration ) -> void
{
    if( test_mode ) {
    return;
}
if( channel == channel::any ) {
    MIX_StopTag( g_mixer, TAG_ALL_SFX, static_cast<Sint64>( duration ) );
        return;
    }
    const int idx = static_cast<int>( channel );
    if( channel_tracks[idx] ) {
        MIX_StopTrack( channel_tracks[idx], ms_to_frames( duration ) );
    }
}

auto sfx::stop_sound_effect_timed( const channel channel, const int time ) -> void
{
    if( test_mode ) {
    return;
}
if( channel == channel::any ) {
    return;
}
const int idx = static_cast<int>( channel );
if( channel_tracks[idx] ) {
        // SDL3_mixer has no expire-after-N-ms equivalent; treat time as fade-out duration
        MIX_StopTrack( channel_tracks[idx], ms_to_frames( time ) );
    }
}

auto sfx::set_channel_volume( const channel channel, const int volume ) -> int
{
    if( test_mode ) {
    return 0;
}
if( channel == channel::any ) {
    return -1;
}
const int idx   = static_cast<int>( channel );
auto *track     = channel_tracks[idx];
if( !track || !MIX_TrackPlaying( track ) ) {
        return -1;
    }
    if( MIX_GetTrackFadeFrames( track ) != 0 ) {
        return -1;
    }
    const int old_vol = static_cast<int>( MIX_GetTrackGain( track ) * 128.0f );
    MIX_SetTrackGain( track, volume_to_gain( volume ) );
    return old_vol;
}

auto sfx::set_channel_3d_position( const channel channel, const units::angle angle,
                                   int /*distance*/ ) -> void
{
    if( !sound_init_success || channel == channel::any ) {
        return;
    }
    const int idx = static_cast<int>( channel );
    auto *track   = channel_tracks[idx];
    if( !track ) {
        return;
    }
    const float angle_rad = static_cast<float>( to_degrees( angle ) ) * SDL_PI_F / 180.0f;
    const MIX_Point3D pos = { SDL_sinf( angle_rad ), 0.0f, SDL_cosf( angle_rad ) };
    MIX_SetTrack3DPosition( track, &pos );
}

auto sfx::get_channel_volume( const channel channel ) -> int
{
    if( !sound_init_success || channel == channel::any ) {
        return 0;
    }
    const int idx = static_cast<int>( channel );
    auto *track   = channel_tracks[idx];
    if( !track ) {
        return 0;
    }
    return static_cast<int>( MIX_GetTrackGain( track ) * 128.0f );
}

// ── Soundset loading ──────────────────────────────────────────────────────────

auto load_soundset() -> void
{
    // A pack change must not keep loops loaded from the previous pack.
    sfx::reset_ambient_beds();
    ambient_audio_cache.clear();

    const std::string default_path     = PATH_INFO::defaultsounddir();
    const std::string default_soundpack = "basic";
    std::string current_soundpack       = get_option<std::string>( "SOUNDPACKS" );
    std::string soundpack_path;

    if( current_soundpack.empty() ) {
        dbg( DL::Error ) << "Soundpack not set in options or empty.";
        soundpack_path    = default_path;
        current_soundpack = default_soundpack;
    } else {
        dbg( DL::Info ) << "Current soundpack is: " << current_soundpack;
        soundpack_path = SOUNDPACKS[current_soundpack];
    }

    if( soundpack_path.empty() ) {
        dbg( DL::Error ) << "Soundpack with name " << current_soundpack
                         << " can't be found or empty string";
        soundpack_path    = default_path;
        current_soundpack = default_soundpack;
    } else {
        dbg( DL::Info ) << '"' << current_soundpack << '"'
                        << " soundpack: found path: " << soundpack_path;
    }

    current_soundpack_path = soundpack_path;
    try {
        init::load_soundpack_files( soundpack_path );
    } catch( const std::exception &err ) {
        dbg( DL::Error ) << "failed to load sounds: " << err.what();
    }

    for( const id_and_variant &preload : sfx_preload ) {
        const auto &[id, variant] = preload;

        if( variant == "all" ) {
            for( const auto &[key, sfxs] : sfx_resources.sound_effects ) {
                if( key.first == id ) {
                    for( const auto &sfx : sfxs ) {
                        get_sfx_resource( sfx.resource_id );
                    }
                }
            }
        } else {
            const auto find_result = sfx_resources.sound_effects.find( preload );
            if( find_result != sfx_resources.sound_effects.end() ) {
                for( const auto &sfx : find_result->second ) {
                    get_sfx_resource( sfx.resource_id );
                }
            }
        }
    }

    {
        unique_paths.clear();
        std::unordered_map<std::string, int> t_swap;
        unique_paths.swap( t_swap );
    }
    {
        sfx_preload.clear();
        std::vector<id_and_variant> t_swap;
        sfx_preload.swap( t_swap );
    }
}

#endif
