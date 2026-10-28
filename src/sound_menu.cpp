#include "sound_menu.h"

#include "output.h"
#include "translations.h"

#if !defined(SDL_SOUND)
#include "game.h"
#include "messages.h"
#endif

#if defined(SDL_SOUND)
#include <algorithm>
#include <array>
#include <string>

#include "options.h"
#include "sdlsound.h"
#include "sounds.h"
#include "string_formatter.h"
#include "ui.h"

namespace
{
const auto sound_options = std::array<std::string, 5> {
    "SOUND_ENABLED", "MUSIC_ENABLED", "MUSIC_VOLUME", "SOUND_EFFECT_VOLUME", "AMBIENT_SOUND_VOLUME"
};
const auto ambience_bed_options = std::array<std::string, 7> {
    "AMBIENCE_WEATHER", "AMBIENCE_TIME_OF_DAY", "AMBIENCE_INDOORS",
    "AMBIENCE_UNDERGROUND", "AMBIENCE_WIND", "AMBIENCE_CITY", "AMBIENCE_HORDE"
};
constexpr auto volume_step = 8;
constexpr auto volume_max = 128;
constexpr auto ambience_master_row = 5;
constexpr auto ambience_beds_row = 6;

auto on_off( const bool value ) -> std::string
{
    return value ? _( "On" ) : _( "Off" );
}

void show_ambience_beds_menu()
{
    auto menu = uilist();
    menu.title = _( "Ambience beds" );
    menu.text = _( "Left/Right adjusts; Enter toggles.\nChanges apply immediately." );
    menu.w_width_setup = 58;
    menu.filtering = false;
    menu.allow_additional = true;
    menu.additional_actions = {
        { "LEFT", translation() },
        { "RIGHT", translation() }
    };
    menu.addentry( 0, true, 0, _( "Weather" ) );
    menu.addentry( 1, true, 0, _( "Time of day" ) );
    menu.addentry( 2, true, 0, _( "Indoors" ) );
    menu.addentry( 3, true, 0, _( "Underground" ) );
    menu.addentry( 4, true, 0, _( "Wind" ) );
    menu.addentry( 5, true, 0, _( "City" ) );
    menu.addentry( 6, true, 0, _( "Horde" ) );

    const auto refresh = [&]( const int row ) {
        menu.entries[row].ctxt = on_off( get_option<bool>( ambience_bed_options[row] ) );
    };
    for( auto row = 0; row < static_cast<int>( ambience_bed_options.size() ); ++row ) {
        refresh( row );
    }

    while( true ) {
        menu.query();
        if( menu.ret == UILIST_CANCEL || menu.ret == UILIST_ERROR ) {
            break;
        }
        const auto row = menu.selected;
        auto &option = get_options().get_option( ambience_bed_options[row] );
        const bool before = get_option<bool>( ambience_bed_options[row] );
        const bool after = menu.ret == UILIST_ADDITIONAL ? menu.ret_act == "RIGHT" : !before;
        if( before == after ) {
            continue;
        }
        option.setValue( std::string( after ? "true" : "false" ) );
        update_volumes();
        sfx::do_ambient();
        refresh( row );
    }
}
} // namespace
#endif

auto show_sound_menu() -> void
{
#if defined(SDL_SOUND)
    auto menu = uilist();
    menu.title = _( "Sound & volume" );
    menu.text =
        _( "Left/Right adjusts; Enter or click increases or toggles.\nChanges apply immediately.  Close to save." );
    menu.w_width_setup = 58;
    menu.filtering = false;
    menu.allow_additional = true;
    menu.additional_actions = {
        { "LEFT", translation() },
        { "RIGHT", translation() }
    };
    menu.addentry( 0, true, 0, _( "Sound" ) );
    menu.addentry( 1, true, 0, _( "Music" ) );
    menu.addentry( 2, true, 0, _( "Music volume" ) );
    menu.addentry( 3, true, 0, _( "Sound effect volume" ) );
    menu.addentry( 4, true, 0, _( "Ambient volume" ) );
    menu.addentry( ambience_master_row, true, 0, _( "Ambience" ) );
    menu.addentry( ambience_beds_row, true, 0, _( "Ambience beds..." ) );

    const auto refresh_value = [&]( const int row ) {
        if( row < 2 || row == ambience_master_row ) {
            const std::string option = row < 2 ? sound_options[row] : "AMBIENCE_ENABLED";
            menu.entries[row].ctxt = on_off( get_option<bool>( option ) );
        } else if( row < static_cast<int>( sound_options.size() ) ) {
            const auto volume = get_option<int>( sound_options[row] );
            menu.entries[row].ctxt = string_format( "%3d%%", ( volume * 100 + volume_max / 2 ) / volume_max );
        }
    };
    for( auto row = 0; row < static_cast<int>( sound_options.size() ); ++row ) {
        refresh_value( row );
    }
    refresh_value( ambience_master_row );

    while( true ) {
        menu.query();
        if( menu.ret == UILIST_CANCEL || menu.ret == UILIST_ERROR ) {
            break;
        }
        const auto row = menu.selected;
        if( row == ambience_beds_row ) {
            show_ambience_beds_menu();
            continue;
        }
        if( row == ambience_master_row ) {
            const bool before = get_option<bool>( "AMBIENCE_ENABLED" );
            const bool after = menu.ret == UILIST_ADDITIONAL ? menu.ret_act == "RIGHT" : !before;
            if( before == after ) {
                continue;
            }
            get_options().get_option( "AMBIENCE_ENABLED" )
            .setValue( std::string( after ? "true" : "false" ) );
            update_volumes();
            sfx::do_ambient();
            refresh_value( row );
            continue;
        }
        auto &option = get_options().get_option( sound_options[row] );
        if( row < 2 ) {
            const auto before = get_option<bool>( sound_options[row] );
            const auto after = menu.ret == UILIST_ADDITIONAL ? menu.ret_act == "RIGHT" : !before;
            if( before == after ) {
                continue;
            }
            option.setValue( std::string( after ? "true" : "false" ) );
        } else {
            const auto before = get_option<int>( sound_options[row] );
            const auto delta = menu.ret_act == "LEFT" ? -volume_step : volume_step;
            const auto after = std::clamp( before + delta, 0, volume_max );
            if( before == after ) {
                continue;
            }
            option.setValue( after );
        }
        update_volumes();
        sfx::do_ambient();
        if( row == 3 ) {
            sfx::play_variant_sound( "menu_move", "default", 100 );
        }
        refresh_value( row );
    }
    get_options().save();
#else
    // One modal teaches the player their build has no sound; repeating it steals input.
    static auto announced = false;
    if( !announced ) {
        announced = true;
        popup( _( "Sound is unavailable in this build." ) );
    } else if( g && g->w_terrain ) {
        add_msg( m_info, _( "Sound is unavailable in this build." ) );
    }
#endif
}
