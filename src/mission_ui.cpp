#include "game.h" // IWYU pragma: associated

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "avatar.h"
#include "calendar.h"
#include "color.h"
#include "debug.h"
#include "input.h"
#include "game/mission.h"
#include "mission_view.h"
#include "npc.h"
#include "options.h"
#include "output.h"
#include "utils/string_formatter.h"
#include "utils/string_utils.h"
#include "translations.h"
#include "ui.h"
#include "ui_manager.h"

void game::list_missions()
{
    missions_view view;
    catacurses::window w_missions;
    int entries_per_page = 0;

    input_context ctxt( "MISSIONS" );
    ctxt.register_cardinal();
    ctxt.register_action( "CONFIRM" );
    ctxt.register_action( "QUIT" );
    ctxt.register_action( "HELP_KEYBINDINGS" );
    const bool modern = get_option<std::string>( "CONTROL_SCHEME" ) == "modern";
    if( modern ) {
        ctxt.register_action( "COORDINATE" );
        ctxt.register_action( "MOUSE_MOVE" );
        ctxt.register_action( "SELECT" );
        ctxt.register_action( "SEC_SELECT" );
        ctxt.register_action( "SCROLL_UP" );
        ctxt.register_action( "SCROLL_DOWN" );
    }
    ctxt.set_space_action_priority( true );

    ui_adaptor ui;
    ui.on_screen_resize( [&]( ui_adaptor & ui ) {
        w_missions = new_centered_win( FULL_SCREEN_HEIGHT, FULL_SCREEN_WIDTH );

        entries_per_page = getmaxy( w_missions ) - 4;

        ui.position_from_window( w_missions );
    } );
    ui.mark_resize();

    ui.on_redraw( [&]( const ui_adaptor & ) {
        view.draw( w_missions, entries_per_page );
    } );

    bool done = false;
    while( !done ) {
        view.refresh();
        ui_manager::redraw();
        const std::string action = ctxt.handle_input();
        done = view.handle( action, ctxt, w_missions, entries_per_page, modern ) ==
               mission_result::close;
    }
}
