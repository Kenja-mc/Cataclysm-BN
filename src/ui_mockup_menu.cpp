#include "ui_mockup_menu.h"

#include <algorithm>
#include <string>
#include <vector>

#include "action.h"
#include "avatar.h"
#include "cursesdef.h"
#include "game.h"
#include "input.h"
#include "options.h"
#include "output.h"
#include "string_formatter.h"
#include "translations.h"
#include "ui.h"
#include "ui_manager.h"
#include "ui_mockup.h"
#include "ui_mockup_kit.h"

namespace ui_mockup
{

namespace
{

struct menu_entry {
    action_id act;
    std::string label;
    std::string key;
    /// Non-empty when this entry opens the game's action list for a category instead of
    /// being executed directly.
    std::string category;
};

struct menu_group {
    std::string title;
    std::vector<menu_entry> entries;
};

auto get_key_for( const input_context &ctxt, action_id act ) -> std::string
{
    const auto ident = action_ident( act );
    if( ident.empty() ) {
        return {};
    }
    const auto desc = ctxt.get_desc( ident, 1 );
    // "Unbound locally!" is the game's sentence, not a key.
    if( desc.starts_with( "Unbound" ) ) {
        return {};
    }
    return desc;
}

auto make_entry( const input_context &ctxt, action_id act, const std::string &label ) -> menu_entry
{
    return { .act = act, .label = label, .key = get_key_for( ctxt, act ), .category = {} };
}

auto opus_groups( const input_context &ctxt ) -> std::vector<menu_group>
{
    return {
        { _( "ITEMS" ), {
            make_entry( ctxt, ACTION_INVENTORY, _( "Inventory" ) ),
            make_entry( ctxt, ACTION_PICKUP, _( "Pick up" ) ),
            make_entry( ctxt, ACTION_DROP, _( "Drop" ) ),
            make_entry( ctxt, ACTION_WIELD, _( "Wield" ) ),
        } },
        { _( "INTERACT" ), {
            make_entry( ctxt, ACTION_QUICK_STACK, _( "Quick stack" ) ),
            make_entry( ctxt, ACTION_SORT_PILE, _( "Sort pile" ) ),
            make_entry( ctxt, ACTION_OPEN, _( "Open / Close" ) ),
            make_entry( ctxt, ACTION_EXAMINE, _( "Examine" ) ),
        } },
        { _( "INFO" ), {
            make_entry( ctxt, ACTION_PL_INFO, _( "Character" ) ),
            make_entry( ctxt, ACTION_BODY_STATUS, _( "Body status" ) ),
            make_entry( ctxt, ACTION_MAP, _( "Map" ) ),
            make_entry( ctxt, ACTION_MISSIONS, _( "Missions" ) ),
        } },
        { _( "CRAFT" ), {
            make_entry( ctxt, ACTION_CRAFT, _( "Craft" ) ),
            make_entry( ctxt, ACTION_RECRAFT, _( "Recraft last" ) ),
            make_entry( ctxt, ACTION_CONSTRUCT, _( "Construct" ) ),
            make_entry( ctxt, ACTION_DISASSEMBLE, _( "Disassemble" ) ),
        } },
        { _( "VEHICLE" ), {
            make_entry( ctxt, ACTION_CONTROL_VEHICLE, _( "Control" ) ),
            make_entry( ctxt, ACTION_EXAMINE, _( "Examine parts" ) ),
        } },
        { _( "MISC" ), {
            make_entry( ctxt, ACTION_WAIT, _( "Wait / rest" ) ),
            make_entry( ctxt, ACTION_TOGGLE_PANEL_ADM, _( "Sidebar options" ) ),
            make_entry( ctxt, ACTION_KEYBINDINGS, _( "Keybindings" ) ),
            make_entry( ctxt, ACTION_OPTIONS, _( "Options" ) ),
        } },
    };
}

auto m11a_categories( const input_context &ctxt ) -> std::vector<menu_entry>
{
    // Entries with a category drill into the normal action list for it; the rest run directly.
    return {
        { ACTION_LOOK, _( "Look" ), get_key_for( ctxt, ACTION_LOOK ), "look" },
        { ACTION_EXAMINE, _( "Interact" ), get_key_for( ctxt, ACTION_EXAMINE ), "interact" },
        { ACTION_FIRE, _( "Combat" ), get_key_for( ctxt, ACTION_FIRE ), "combat" },
        { ACTION_INVENTORY, _( "Inventory" ), get_key_for( ctxt, ACTION_INVENTORY ), "inventory" },
        { ACTION_CRAFT, _( "Craft" ), get_key_for( ctxt, ACTION_CRAFT ), "craft" },
        { ACTION_PL_INFO, _( "Info" ), get_key_for( ctxt, ACTION_PL_INFO ), "info" },
        { ACTION_WAIT, _( "Misc" ), get_key_for( ctxt, ACTION_WAIT ), "misc" },
        { ACTION_SAVE, _( "Save and Quit" ), get_key_for( ctxt, ACTION_SAVE ), {} },
        { ACTION_OPEN_WIKI, _( "Open Wiki" ), get_key_for( ctxt, ACTION_OPEN_WIKI ), {} },
        { ACTION_HELP, _( "View Help" ), get_key_for( ctxt, ACTION_HELP ), {} },
    };
}

/// Runs a chosen category entry: drills into the game list, or returns the action itself.
auto activate_entry( const menu_entry &entry ) -> action_id
{
    return entry.category.empty() ? entry.act : handle_action_menu_category( entry.category );
}

auto digit_to_index( int ch ) -> int
{
    if( ch >= '1' && ch <= '9' ) {
        return ch - '1';
    }
    if( ch == '0' ) {
        return 9;
    }
    return -1;
}

auto run_opus_a() -> action_id
{
    const auto ctxt = get_default_mode_input_context();
    const auto groups = opus_groups( ctxt );
    const auto cols = 3;
    const auto rows = 2;
    const auto pw = 140;
    const auto ph = 26;
    const auto ox = ( 160 - pw ) / 2;
    const auto oy = ( 45 - ph ) / 2;

    auto col_sel = 0;
    auto row_sel = 0;
    auto cur_entry = 0;

    input_context ictxt( "ACTION_MENU" );
    ictxt.register_action( "UP" );
    ictxt.register_action( "DOWN" );
    ictxt.register_action( "LEFT" );
    ictxt.register_action( "RIGHT" );
    ictxt.register_action( "CONFIRM" );
    ictxt.register_action( "QUIT" );
    ictxt.register_action( "ANY_INPUT" );

    catacurses::window win;
    ui_adaptor ui;
    ui.on_screen_resize( [&]( ui_adaptor & ) {
        win = catacurses::newwin( ph, pw, point( ox, oy ) );
        ui.position_from_window( win );
    } );
    ui.mark_resize();
    ui.on_redraw( [&]( ui_adaptor & ) {
        werase( win );
        kit::frame( win, { .style = kit::border::sharp, .color = pal::border(),
                           .title = _( "ACTIONS" ), .title_color = pal::title(),
                           .right_title = _( "Esc closes" ), .right_color = pal::muted() } );
        const auto gw = ( pw - 4 ) / cols;
        for( auto r = 0; r < rows; ++r ) {
            for( auto c = 0; c < cols; ++c ) {
                const auto gi = r * cols + c;
                if( gi >= static_cast<int>( groups.size() ) ) {
                    continue;
                }
                const auto &g = groups[gi];
                const auto gx = 2 + c * gw;
                const auto gy = 2 + r * 7;
                const auto is_cur = ( c == col_sel && r == row_sel );
                const auto tc = is_cur ? pal::accent() : pal::title();
                kit::text( win, point( gx, gy ), tc, g.title );
                for( auto i = 0; i < static_cast<int>( g.entries.size() ); ++i ) {
                    const auto &e = g.entries[i];
                    const auto ey = gy + 1 + i;
                    // The group under the cursor keeps a moved marker on its first entry.
                    const auto here = is_cur && i == cur_entry;
                    if( here ) {
                        kit::fill( win, { .at = point( gx - 1, ey ), .width = gw - 1, .height = 1 },
                                   c_black_cyan );
                    }
                    const auto ec = here ? c_black_cyan : pal::text();
                    kit::text( win, point( gx, ey ), here ? c_black_cyan : c_light_green,
                               string_format( "%d", i + 1 ) );
                    kit::text( win, point( gx + 2, ey ), ec, e.label );
                }
            }
        }
        const auto fy = ph - 3;
        kit::hline( win, point( 1, fy - 1 ), pw - 2, pal::accent() );
        kit::text( win, point( 2, fy ), pal::accent(),
                   _( "Type a number in the group under the cursor, or use arrow keys and Enter." ) );
        kit::hline( win, point( 1, fy + 1 ), pw - 2, pal::accent() );
        wnoutrefresh( win );
    } );

    while( true ) {
        ui_manager::redraw();
        const auto action = ictxt.handle_input();
        if( action == "QUIT" ) {
            return ACTION_NULL;
        }
        if( action == "UP" ) {
            const auto gi = row_sel * cols + col_sel;
            if( gi < static_cast<int>( groups.size() ) && cur_entry > 0 ) {
                cur_entry--;
            } else {
                row_sel = std::max( 0, row_sel - 1 );
                cur_entry = 0;
            }
        } else if( action == "DOWN" ) {
            const auto gi = row_sel * cols + col_sel;
            if( gi < static_cast<int>( groups.size() ) && cur_entry < static_cast<int>( groups[gi].entries.size() ) - 1 ) {
                cur_entry++;
            } else {
                row_sel = std::min( rows - 1, row_sel + 1 );
                cur_entry = 0;
            }
        } else if( action == "LEFT" ) {
            col_sel = std::max( 0, col_sel - 1 );
            cur_entry = 0;
        } else if( action == "RIGHT" ) {
            col_sel = std::min( cols - 1, col_sel + 1 );
            cur_entry = 0;
        } else if( action == "CONFIRM" ) {
            const auto gi = row_sel * cols + col_sel;
            if( gi < static_cast<int>( groups.size() ) && !groups[gi].entries.empty() ) {
                if( cur_entry < static_cast<int>( groups[gi].entries.size() ) ) {
                    return groups[gi].entries[cur_entry].act;
                }
                return groups[gi].entries[0].act;
            }
        } else if( action == "ANY_INPUT" ) {
            const auto raw = ictxt.get_raw_input();
            if( raw.type == input_event_t::keyboard && !raw.sequence.empty() ) {
                const auto ch = raw.sequence[0];
                const auto idx = digit_to_index( ch );
                if( idx >= 0 && idx < 4 ) {
                    const auto gi = row_sel * cols + col_sel;
                    if( gi < static_cast<int>( groups.size() ) &&
                        idx < static_cast<int>( groups[gi].entries.size() ) ) {
                        return groups[gi].entries[idx].act;
                    }
                }
            }
        }
    }
}

auto run_opus_b() -> action_id
{
    const auto ctxt = get_default_mode_input_context();
    const auto groups = opus_groups( ctxt );
    const auto pw = 120;
    const auto ph = 32;
    const auto ox = ( 160 - pw ) / 2;
    const auto oy = ( 45 - ph ) / 2;

    auto cat_sel = 0;
    auto act_sel = 0;

    input_context ictxt( "ACTION_MENU" );
    ictxt.register_action( "UP" );
    ictxt.register_action( "DOWN" );
    ictxt.register_action( "LEFT" );
    ictxt.register_action( "RIGHT" );
    ictxt.register_action( "CONFIRM" );
    ictxt.register_action( "QUIT" );

    catacurses::window win;
    ui_adaptor ui;
    ui.on_screen_resize( [&]( ui_adaptor & ) {
        win = catacurses::newwin( ph, pw, point( ox, oy ) );
        ui.position_from_window( win );
    } );
    ui.mark_resize();
    ui.on_redraw( [&]( ui_adaptor & ) {
        werase( win );
        kit::frame( win, { .style = kit::border::sharp, .color = pal::border(),
                           .title = _( "CATEGORIES" ), .title_color = pal::title(), .right_title = {} } );
        const auto left_w = 20;
        for( auto i = 0; i < static_cast<int>( groups.size() ); ++i ) {
            const auto y = 2 + i;
            if( i == cat_sel ) {
                kit::fill( win, { .at = point( 1, y ), .width = left_w, .height = 1 }, c_black_cyan );
                kit::text( win, point( 2, y ), c_black_cyan, groups[i].title );
            } else {
                kit::text( win, point( 2, y ), pal::text(), groups[i].title );
            }
        }
        kit::vline( win, point( left_w + 1, 1 ), ph - 4, pal::border() );
        const auto &cur_g = groups[cat_sel];
        if( act_sel >= static_cast<int>( cur_g.entries.size() ) ) {
            act_sel = std::max( 0, static_cast<int>( cur_g.entries.size() ) - 1 );
        }
        const auto right_x = left_w + 3;
        for( auto i = 0; i < static_cast<int>( cur_g.entries.size() ); ++i ) {
            const auto &e = cur_g.entries[i];
            const auto y = 2 + i;
            if( i == act_sel ) {
                kit::fill( win, { .at = point( right_x - 1, y ), .width = pw - right_x - 1, .height = 1 }, c_black_cyan );
                kit::text( win, point( right_x, y ), c_black_cyan, e.label );
                kit::text_right( win, y, pw - 2, c_black_cyan, e.key );
            } else {
                kit::text( win, point( right_x, y ), pal::text(), e.label );
                kit::text_right( win, y, pw - 2, pal::muted(), e.key );
            }
        }
        const auto det_y = ph - 8;
        kit::hline( win, point( right_x - 1, det_y ), pw - right_x - 1, pal::border() );
        if( !cur_g.entries.empty() ) {
            const auto &sel = cur_g.entries[act_sel];
            kit::text( win, point( right_x, det_y + 1 ), pal::accent(),
                       string_format( _( "Selected action: %s" ), sel.label ) );
            kit::text( win, point( right_x, det_y + 2 ), pal::text(),
                       string_format( _( "Opens the %s interface." ), sel.label ) );
            kit::text( win, point( right_x, det_y + 3 ), pal::muted(),
                       string_format( _( "Also bound to %s on the map." ), sel.key.empty() ? _( "nothing" ) : sel.key ) );
        }
        kit::text( win, point( 2, ph - 2 ), pal::muted(),
                   _( "\u2191\u2193 move  \u2194 category  Enter run" ) );
        wnoutrefresh( win );
    } );

    while( true ) {
        ui_manager::redraw();
        const auto action = ictxt.handle_input();
        if( action == "QUIT" ) {
            return ACTION_NULL;
        }
        if( action == "UP" ) {
            act_sel = std::max( 0, act_sel - 1 );
        } else if( action == "DOWN" ) {
            const auto &g = groups[cat_sel];
            act_sel = std::min( static_cast<int>( g.entries.size() ) - 1, act_sel + 1 );
        } else if( action == "LEFT" ) {
            cat_sel = std::max( 0, cat_sel - 1 );
            act_sel = 0;
        } else if( action == "RIGHT" ) {
            cat_sel = std::min( static_cast<int>( groups.size() ) - 1, cat_sel + 1 );
            act_sel = 0;
        } else if( action == "CONFIRM" ) {
            const auto &g = groups[cat_sel];
            if( act_sel < static_cast<int>( g.entries.size() ) ) {
                return g.entries[act_sel].act;
            }
        }
    }
}

auto run_m11a_a() -> action_id
{
    const auto ctxt = get_default_mode_input_context();
    const auto cats = m11a_categories( ctxt );
    const auto pw = 100;
    const auto ph = 24;
    const auto ox = ( 160 - pw ) / 2;
    const auto oy = ( 45 - ph ) / 2;
    auto sel = 0;

    input_context ictxt( "ACTION_MENU" );
    ictxt.register_action( "UP" );
    ictxt.register_action( "DOWN" );
    ictxt.register_action( "CONFIRM" );
    ictxt.register_action( "QUIT" );
    ictxt.register_action( "ANY_INPUT" );

    catacurses::window win;
    ui_adaptor ui;
    ui.on_screen_resize( [&]( ui_adaptor & ) {
        win = catacurses::newwin( ph, pw, point( ox, oy ) );
        ui.position_from_window( win );
    } );
    ui.mark_resize();
    ui.on_redraw( [&]( ui_adaptor & ) {
        werase( win );
        kit::frame( win, { .style = kit::border::twin, .color = pal::border(),
                           .title = _( "ACTIONS" ), .title_color = pal::title(),
                           .right_title = _( "[Esc] close [?] keys" ), .right_color = pal::muted() } );
        kit::text( win, point( 2, 1 ), pal::muted(), _( "/ filter actions\u2026                                     type to filter \u00b7 Enter runs" ) );
        struct section { std::string name; int start; int count; };
        const auto secs = std::vector<section>{
            { _( "TARGET & WORLD" ), 0, 3 },
            { _( "ITEMS" ), 3, 2 },
            { _( "CHARACTER" ), 5, 2 },
            { _( "SYSTEM" ), 7, 3 },
        };
        auto y = 3;
        for( const auto &sec : secs ) {
            kit::text( win, point( 2, y ), pal::focus(), sec.name );
            y++;
            for( auto i = 0; i < sec.count && sec.start + i < static_cast<int>( cats.size() ); ++i ) {
                const auto idx = sec.start + i;
                const auto &c = cats[idx];
                const auto is_sel = idx == sel;
                const auto prefix = is_sel ? "> " : "  ";
                const auto num_ch = ( idx < 9 ) ? string_format( "%d", idx + 1 ) : "0";
                kit::text( win, point( 2, y ), pal::text(), prefix );
                kit::text( win, point( 4, y ), c_light_green, num_ch );
                kit::text( win, point( 6, y ), is_sel ? pal::accent() : pal::text(), c.label );
                const auto desc = ( idx == 0 ) ? _( "inspect a tile, monster or item" ) :
                                  ( idx == 1 ) ? _( "open doors, use furniture, talk" ) :
                                  ( idx == 2 ) ? _( "fire, throw, aim, reload" ) :
                                  ( idx == 3 ) ? _( "carry, wear, wield, drop" ) :
                                  ( idx == 4 ) ? _( "recipes from nearby tools" ) :
                                  ( idx == 5 ) ? _( "character sheet, skills, missions" ) :
                                  ( idx == 6 ) ? _( "sleep, wait and other actions" ) :
                                  ( idx == 7 ) ? _( "save, then exit to the main menu" ) :
                                  ( idx == 8 ) ? _( "in-game help pages" ) :
                                  _( "key bindings and controls" );
                kit::text( win, point( 24, y ), pal::muted(), desc );
                y++;
            }
        }
        kit::text( win, point( 0, ph - 4 ), pal::border(), "\u255f" );
        kit::hline( win, point( 1, ph - 4 ), pw - 2, pal::border(), "\u2500" );
        kit::text( win, point( pw - 1, ph - 4 ), pal::border(), "\u2562" );
        const auto bound = static_cast<int>( std::count_if( cats.begin(), cats.end(),
        []( const menu_entry & e ) {
            return !e.key.empty();
        } ) );
        kit::text( win, point( 2, ph - 3 ), pal::muted(),
                   string_format( _( "%d actions \u00b7 %d bound \u00b7 [1-0] run directly" ), cats.size(), bound ) );
        kit::text( win, point( 2, ph - 2 ), pal::muted(),
                   _( "\u2191\u2193 select \u00b7 Enter run \u00b7 / filter \u00b7 Esc close \u00b7 keys are unchanged" ) );
        wnoutrefresh( win );
    } );

    while( true ) {
        ui_manager::redraw();
        const auto action = ictxt.handle_input();
        if( action == "QUIT" ) {
            return ACTION_NULL;
        }
        if( action == "UP" ) {
            sel = std::max( 0, sel - 1 );
        } else if( action == "DOWN" ) {
            sel = std::min( static_cast<int>( cats.size() ) - 1, sel + 1 );
        } else if( action == "CONFIRM" ) {
            return activate_entry( cats[sel] );
        } else if( action == "ANY_INPUT" ) {
            const auto raw = ictxt.get_raw_input();
            if( raw.type == input_event_t::keyboard && !raw.sequence.empty() ) {
                const auto idx = digit_to_index( raw.sequence[0] );
                if( idx >= 0 && idx < static_cast<int>( cats.size() ) ) {
                    return activate_entry( cats[idx] );
                }
            }
        }
    }
}

auto run_m11a_b() -> action_id
{
    const auto ctxt = get_default_mode_input_context();
    const auto cats = m11a_categories( ctxt );
    const auto pw = 110;
    const auto ph = 28;
    const auto ox = ( 160 - pw ) / 2;
    const auto oy = ( 45 - ph ) / 2;
    auto sel = 0;

    input_context ictxt( "ACTION_MENU" );
    ictxt.register_action( "UP" );
    ictxt.register_action( "DOWN" );
    ictxt.register_action( "LEFT" );
    ictxt.register_action( "RIGHT" );
    ictxt.register_action( "CONFIRM" );
    ictxt.register_action( "QUIT" );
    ictxt.register_action( "ANY_INPUT" );

    catacurses::window win;
    ui_adaptor ui;
    ui.on_screen_resize( [&]( ui_adaptor & ) {
        win = catacurses::newwin( ph, pw, point( ox, oy ) );
        ui.position_from_window( win );
    } );
    ui.mark_resize();
    ui.on_redraw( [&]( ui_adaptor & ) {
        werase( win );
        kit::frame( win, { .style = kit::border::twin, .color = pal::border(),
                           .title = _( "ACTIONS \u00b7 palette" ), .title_color = pal::title(),
                           .right_title = _( "[Esc] close" ), .right_color = pal::muted() } );
        kit::text( win, point( 2, 1 ), pal::muted(), _( "/ filter\u2026" ) );
        const auto left_w = 42;
        const auto detail_x = left_w + 2;
        const auto detail_w = pw - detail_x - 2;
        struct section { std::string name; int start; int count; };
        const auto secs = std::vector<section>{
            { _( "WORLD" ), 0, 3 }, { _( "ITEMS" ), 3, 2 },
            { _( "CHARACTER" ), 5, 2 }, { _( "SYSTEM" ), 7, 3 },
        };
        auto y = 3;
        for( const auto &sec : secs ) {
            kit::text( win, point( 2, y ), pal::focus(), sec.name );
            y++;
            for( auto i = 0; i < sec.count && sec.start + i < static_cast<int>( cats.size() ); ++i ) {
                const auto idx = sec.start + i;
                const auto &c = cats[idx];
                const auto is_sel = idx == sel;
                const auto prefix = is_sel ? "> " : "  ";
                const auto num_ch = ( idx < 9 ) ? string_format( "%d", idx + 1 ) : "0";
                const auto cost = ( idx < 3 ) ? _( "1 turn" ) : ( idx == 6 ) ? _( "varies" ) : _( "0 turns" );
                if( is_sel ) {
                    kit::fill( win, { .at = point( 1, y ), .width = left_w, .height = 1 }, c_black_cyan );
                }
                kit::text( win, point( 2, y ), is_sel ? c_black_cyan : pal::text(), prefix );
                kit::text( win, point( 4, y ), is_sel ? c_black_cyan : c_light_green, num_ch );
                kit::text( win, point( 6, y ), is_sel ? c_black_cyan : pal::text(), c.label );
                kit::text( win, point( 24, y ), is_sel ? c_black_cyan : pal::muted(), cost );
                y++;
            }
        }
        // Sharply drawn detail card, inset from the outer twin frame.
        const auto dy = 3;
        const auto dh = ph - dy - 5;
        // Top border with corners.
        kit::text( win, point( detail_x, dy - 1 ), pal::border(), "\u250c" );
        kit::hline( win, point( detail_x + 1, dy - 1 ), detail_w - 2, pal::border(), "\u2500" );
        kit::text( win, point( detail_x + detail_w - 1, dy - 1 ), pal::border(), "\u2510" );
        // Bottom border with corners.
        kit::text( win, point( detail_x, dy + dh ), pal::border(), "\u2514" );
        kit::hline( win, point( detail_x + 1, dy + dh ), detail_w - 2, pal::border(), "\u2500" );
        kit::text( win, point( detail_x + detail_w - 1, dy + dh ), pal::border(), "\u2518" );
        // Vertical borders.
        kit::vline( win, point( detail_x, dy ), dh, pal::border() );
        kit::vline( win, point( detail_x + detail_w - 1, dy ), dh, pal::border() );
        if( sel < static_cast<int>( cats.size() ) ) {
            const auto &c = cats[sel];
            const auto dtl_title = string_format( " %s ", c.label );
            kit::text( win, point( detail_x + 1, dy - 1 ), pal::focus(), dtl_title );
            kit::text( win, point( detail_x + 1, dy ), pal::text(),
                       string_format( _( "Inspect via %s." ), c.label ) );
            kit::text( win, point( detail_x + 1, dy + 2 ), pal::muted(), _( "TARGET   any visible tile" ) );
            kit::text( win, point( detail_x + 1, dy + 3 ), pal::muted(), _( "RANGE    line of sight" ) );
            kit::text( win, point( detail_x + 1, dy + 4 ), pal::muted(), _( "COST     0 turns" ) );
            kit::text( win, point( detail_x + 1, dy + 5 ), pal::muted(), _( "OPENS    cursor" ) );
            kit::text( win, point( detail_x + 1, dy + 6 ), pal::muted(), _( "RETURNS  on Esc" ) );
            kit::hline( win, point( detail_x + 1, dy + 8 ), detail_w - 2, pal::border() );
            kit::text( win, point( detail_x + 1, dy + 9 ), pal::focus(), _( "RELATED KEYS" ) );
            kit::text( win, point( detail_x + 1, dy + 10 ), pal::text(),
                       string_format( "[%s] primary", c.key.empty() ? _( "unbound" ) : c.key ) );
            kit::text( win, point( detail_x + 1, dy + 11 ), pal::text(), _( "[Esc] close menu" ) );
            kit::hline( win, point( detail_x + 1, dy + 13 ), detail_w - 2, pal::border() );
            kit::text( win, point( detail_x + 1, dy + 14 ), pal::focus(), _( "WHY THIS PANE" ) );
            kit::text( win, point( detail_x + 1, dy + 15 ), pal::text(),
                       _( "One line of explanation beats a separate" ) );
            kit::text( win, point( detail_x + 1, dy + 16 ), pal::text(),
                       _( "wiki page for new players; veterans can" ) );
            kit::text( win, point( detail_x + 1, dy + 17 ), pal::text(),
                       _( "ignore it.  Descriptions are static text." ) );
        }
        const auto hy = ph - 4;
        kit::text( win, point( 2, hy ), pal::muted(), _( "[\u2190\u2192] move  [Enter] run" ) );
        kit::text( win, point( 2, hy + 1 ), pal::muted(), _( "[1-0] actions run directly" ) );
        kit::text( win, point( 2, hy + 2 ), pal::muted(), _( "a-b stay reserved" ) );
        wnoutrefresh( win );
    } );

    while( true ) {
        ui_manager::redraw();
        const auto action = ictxt.handle_input();
        if( action == "QUIT" ) {
            return ACTION_NULL;
        }
        if( action == "UP" ) {
            sel = std::max( 0, sel - 1 );
        } else if( action == "DOWN" ) {
            sel = std::min( static_cast<int>( cats.size() ) - 1, sel + 1 );
        } else if( action == "CONFIRM" ) {
            return activate_entry( cats[sel] );
        } else if( action == "ANY_INPUT" ) {
            const auto raw = ictxt.get_raw_input();
            if( raw.type == input_event_t::keyboard && !raw.sequence.empty() ) {
                const auto idx = digit_to_index( raw.sequence[0] );
                if( idx >= 0 && idx < static_cast<int>( cats.size() ) ) {
                    return activate_entry( cats[idx] );
                }
            }
        }
    }
}

auto run_m11a_c() -> action_id
{
    const auto ctxt = get_default_mode_input_context();
    const auto cats = m11a_categories( ctxt );
    const auto pw = 110;
    const auto ph = 26;
    const auto ox = ( 160 - pw ) / 2;
    const auto oy = ( 45 - ph ) / 2;

    input_context ictxt( "ACTION_MENU" );
    ictxt.register_action( "QUIT" );
    ictxt.register_action( "ANY_INPUT" );

    catacurses::window win;
    ui_adaptor ui;
    ui.on_screen_resize( [&]( ui_adaptor & ) {
        win = catacurses::newwin( ph, pw, point( ox, oy ) );
        ui.position_from_window( win );
    } );
    ui.mark_resize();
    ui.on_redraw( [&]( ui_adaptor & ) {
        werase( win );
        kit::frame( win, { .style = kit::border::twin, .color = pal::border(),
                           .title = _( "ACTIONS / KEYMAP" ), .title_color = pal::title(),
                           .right_title = _( "[Esc] close" ), .right_color = pal::muted() } );
        kit::text( win, point( 2, 1 ), pal::accent(), _( "PRESS A KEY \u2014 NO CURSOR, NO ENTER" ) );
        const auto col_w = 26;
        const auto col_x = []( int i ) { return 2 + i * col_w; };
        // Column 1: WORLD / ITEMS / CHARACTER sections stacked, matching the sheet.
        struct line { std::string text; bool header; int entry; };
        const auto col1 = std::vector<line>{
            { _( "WORLD" ), true, -1 },
            { _( "Look" ), false, 0 },
            { _( "Interact" ), false, 1 },
            { _( "Combat" ), false, 2 },
            { _( "ITEMS" ), true, -1 },
            { _( "Inventory" ), false, 3 },
            { _( "Craft" ), false, 4 },
            { _( "CHARACTER" ), true, -1 },
            { _( "Info" ), false, 5 },
            { _( "Misc" ), false, 6 },
        };
        auto row = 3;
        for( const auto &ln : col1 ) {
            if( ln.header ) {
                kit::text( win, point( col_x( 0 ), row ), pal::focus(), ln.text );
            } else {
                const auto &c = cats[ln.entry];
                const auto num_ch = ( ln.entry < 9 ) ? string_format( "%d", ln.entry + 1 ) : "0";
                kit::text( win, point( col_x( 0 ), row ), c_light_green, num_ch );
                kit::text( win, point( col_x( 0 ) + 3, row ), pal::text(), c.label );
            }
            row++;
        }
        // Column 2: SYSTEM.
        kit::text( win, point( col_x( 1 ), 3 ), pal::focus(), _( "SYSTEM" ) );
        for( auto i = 0; i < 3; ++i ) {
            const auto idx = 7 + i;
            const auto &c = cats[idx];
            const auto num_ch = ( idx < 9 ) ? string_format( "%d", idx + 1 ) : "0";
            kit::text( win, point( col_x( 1 ), 4 + i ), c_light_green, num_ch );
            kit::text( win, point( col_x( 1 ) + 3, 4 + i ), pal::text(), c.label );
        }
        // Column 3: RESERVED.
        kit::text( win, point( col_x( 2 ), 3 ), pal::focus(), _( "RESERVED" ) );
        kit::text( win, point( col_x( 2 ), 4 ), pal::muted(), _( "a  \u2014" ) );
        kit::text( win, point( col_x( 2 ), 5 ), pal::muted(), _( "b  \u2014" ) );
        // Column 4: COMMON PAIRS.
        kit::text( win, point( col_x( 3 ), 3 ), pal::focus(), _( "COMMON PAIRS" ) );
        kit::text( win, point( col_x( 3 ), 4 ), pal::muted(), _( "[1] then [2]" ) );
        kit::text( win, point( col_x( 3 ), 5 ), pal::muted(), _( "  look, then interact" ) );
        kit::text( win, point( col_x( 3 ), 6 ), pal::muted(), _( "[4] then [F5]" ) );
        kit::text( win, point( col_x( 3 ), 7 ), pal::muted(), _( "  inventory, then craft" ) );
        kit::text( win, point( col_x( 3 ), 8 ), pal::muted(), _( "[6] then [Tab]" ) );
        kit::text( win, point( col_x( 3 ), 9 ), pal::muted(), _( "  info, then needs" ) );
        kit::text( win, point( col_x( 3 ), 11 ), pal::muted(), _( "pairs are hints, not macros" ) );
        const auto fy = ph - 5;
        kit::text( win, point( 2, fy ), pal::muted(),
                   _( "All upstream bindings shown. Direct execution is unchanged." ) );
        kit::text( win, point( 2, fy + 1 ), pal::muted(),
                   _( "Hover descriptions are impossible in a terminal, so this sheet trades them" ) );
        kit::text( win, point( 2, fy + 2 ), pal::muted(),
                   _( "for a single glance. The old list stays available under an option." ) );
        kit::text( win, point( 2, ph - 2 ), pal::muted(),
                   _( "[?] full key help \u00b7 [Esc] close \u00b7 classic menu option" ) );
        wnoutrefresh( win );
    } );

    while( true ) {
        ui_manager::redraw();
        const auto action = ictxt.handle_input();
        if( action == "QUIT" ) {
            return ACTION_NULL;
        }
        if( action == "ANY_INPUT" ) {
            const auto raw = ictxt.get_raw_input();
            if( raw.type == input_event_t::keyboard && !raw.sequence.empty() ) {
                const auto idx = digit_to_index( raw.sequence[0] );
                if( idx >= 0 && idx < static_cast<int>( cats.size() ) ) {
                    return activate_entry( cats[idx] );
                }
            }
        }
    }
}

} // namespace

auto run_action_menu() -> action_id
{
    const auto variant = menu_variant();
    if( variant == "opus_a" ) {
        return run_opus_a();
    }
    if( variant == "opus_b" ) {
        return run_opus_b();
    }
    if( variant == "m11a_a" ) {
        return run_m11a_a();
    }
    if( variant == "m11a_b" ) {
        return run_m11a_b();
    }
    if( variant == "m11a_c" ) {
        return run_m11a_c();
    }
    return ACTION_NULL;
}

} // namespace ui_mockup