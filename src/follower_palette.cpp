#include "follower_palette.h"

#include "npctalk.h"
#include "avatar.h"
#include "character_functions.h"
#include "creature.h"
#include "dialogue.h" // IWYU pragma: associated
#include "game.h"
#include "game/mission.h"
#include "monster.h"
#include "npc.h"
#include "npctrade.h"
#include "player_activity.h"
#include "sounds.h"
#include "utils/string_formatter.h"
#include "translations.h"
#include "ui.h"
#include "vehicle/vehicle.h"
#include "vehicle/vehicle_part.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace
{

enum follower_palette_entry {
    PALETTE_DONE,
    PALETTE_ENGAGEMENT,
    PALETTE_AIM,
    PALETTE_CBM_RESERVE,
    PALETTE_CBM_RECHARGE,
    PALETTE_USE_GUNS,
    PALETTE_USE_SILENT,
    PALETTE_ALLOW_SLEEP,
    PALETTE_FOLLOW_CLOSE,
    PALETTE_ALLOW_BASH,
    PALETTE_ALLOW_PULP,
    PALETTE_ALLOW_PICK_UP,
    PALETTE_COPY_RULES
};

constexpr auto engagement_steps = std::array<combat_engagement, 7> { {
        combat_engagement::NONE, combat_engagement::CLOSE, combat_engagement::WEAK,
        combat_engagement::HIT, combat_engagement::ALL, combat_engagement::FREE_FIRE,
        combat_engagement::NO_MOVE
    }
};
constexpr auto aim_steps = std::array<aim_rule, 4> { {
        aim_rule::WHEN_CONVENIENT, aim_rule::SPRAY, aim_rule::PRECISE, aim_rule::STRICTLY_PRECISE
    }
};
constexpr auto cbm_reserve_steps = std::array<cbm_reserve_rule, 5> { {
        cbm_reserve_rule::CBM_RESERVE_ALL, cbm_reserve_rule::CBM_RESERVE_MOST,
        cbm_reserve_rule::CBM_RESERVE_SOME, cbm_reserve_rule::CBM_RESERVE_LITTLE,
        cbm_reserve_rule::CBM_RESERVE_NONE
    }
};
constexpr auto cbm_recharge_steps = std::array<cbm_recharge_rule, 5> { {
        cbm_recharge_rule::CBM_RECHARGE_ALL, cbm_recharge_rule::CBM_RECHARGE_MOST,
        cbm_recharge_rule::CBM_RECHARGE_SOME, cbm_recharge_rule::CBM_RECHARGE_LITTLE,
        cbm_recharge_rule::CBM_RECHARGE_NONE
    }
};

template<typename T, size_t N>
auto next_step( const T current, const std::array<T, N> &steps ) -> T
{
    namespace ranges = std::ranges;
    const auto found = ranges::find( steps, current );
    if( found == steps.end() ) {
        return steps.front();
    }
    const auto index = static_cast<size_t>( found - steps.begin() );
    return steps[( index + 1 ) % N];
}

auto engagement_label( const combat_engagement rule ) -> std::string
{
    switch( rule ) {
        case combat_engagement::NONE:
            return _( "Don't fight" );
        case combat_engagement::CLOSE:
            return _( "Close" );
        case combat_engagement::WEAK:
            return _( "Weak" );
        case combat_engagement::HIT:
            return _( "Only if attacked" );
        case combat_engagement::ALL:
            return _( "All hostiles" );
        case combat_engagement::FREE_FIRE:
            return _( "Free fire (no move)" );
        case combat_engagement::NO_MOVE:
            return _( "No move" );
    }
    return {};
}

auto aim_label( const aim_rule rule ) -> std::string
{
    switch( rule ) {
        case aim_rule::WHEN_CONVENIENT:
            return _( "When convenient" );
        case aim_rule::SPRAY:
            return _( "Spray" );
        case aim_rule::PRECISE:
            return _( "Precise" );
        case aim_rule::STRICTLY_PRECISE:
            return _( "Strictly precise" );
    }
    return {};
}

auto cbm_reserve_label( const cbm_reserve_rule rule ) -> std::string
{
    switch( rule ) {
        case cbm_reserve_rule::CBM_RESERVE_ALL:
            return _( "All (100%)" );
        case cbm_reserve_rule::CBM_RESERVE_MOST:
            return _( "Most (75%)" );
        case cbm_reserve_rule::CBM_RESERVE_SOME:
            return _( "Some (50%)" );
        case cbm_reserve_rule::CBM_RESERVE_LITTLE:
            return _( "Little (25%)" );
        case cbm_reserve_rule::CBM_RESERVE_NONE:
            return _( "None" );
    }
    return {};
}

auto cbm_recharge_label( const cbm_recharge_rule rule ) -> std::string
{
    switch( rule ) {
        case cbm_recharge_rule::CBM_RECHARGE_ALL:
            return _( "All (90%)" );
        case cbm_recharge_rule::CBM_RECHARGE_MOST:
            return _( "Most (75%)" );
        case cbm_recharge_rule::CBM_RECHARGE_SOME:
            return _( "Some (50%)" );
        case cbm_recharge_rule::CBM_RECHARGE_LITTLE:
            return _( "Little (25%)" );
        case cbm_recharge_rule::CBM_RECHARGE_NONE:
            return _( "None (10%)" );
    }
    return {};
}

auto palette_toggle_rule( npc &guy, const ally_rule rule ) -> void
{
    const auto enable = !guy.rules.has_flag( rule );
    guy.rules.clear_override( rule );
    guy.rules.disable_override( rule );
    if( enable ) {
        guy.rules.set_flag( rule );
    } else {
        guy.rules.clear_flag( rule );
    }
    guy.wield_better_weapon();
}

}

auto follower_command_palette( const std::vector<npc *> &npc_list,
                               const npc_picker pick_npc ) -> void
{
    const auto picked = pick_npc( npc_list, _( "Whose rules?" ), false );
    if( picked < 0 ) {
        return;
    }
    auto &guy = *npc_list[picked];

    auto done = false;
    auto nmenu = uilist{};

    while( !done ) {
        nmenu.reset();
        nmenu.text = string_format( _( "Follower commands: %s" ), guy.name );
        nmenu.desc_enabled = true;
        const auto hp = guy.hp_description();
        nmenu.footer_text = guy.short_description() + "\n" + hp.first;

        nmenu.addentry( PALETTE_ENGAGEMENT, true, 'e', string_format( _( "Combat engagement: %s" ),
                        engagement_label( guy.rules.engagement ) ) );
        nmenu.addentry( PALETTE_AIM, true, 'a', string_format( _( "Aim rule: %s" ),
                        aim_label( guy.rules.aim ) ) );
        if( guy.has_bionics() ) {
            nmenu.addentry( PALETTE_CBM_RESERVE, true, 'r', string_format( _( "CBM reserve: %s" ),
                            cbm_reserve_label( guy.rules.cbm_reserve ) ) );
            nmenu.addentry( PALETTE_CBM_RECHARGE, true, 'c', string_format( _( "CBM recharge: %s" ),
                            cbm_recharge_label( guy.rules.cbm_recharge ) ) );
        }
        nmenu.addentry( PALETTE_USE_GUNS, true, 'g',
                        guy.rules.has_flag( ally_rule::use_guns ) ?
                        _( "Use guns: ON" ) : _( "Use guns: OFF" ) );
        nmenu.addentry( PALETTE_USE_SILENT, true, 's',
                        guy.rules.has_flag( ally_rule::use_silent ) ?
                        _( "Use silent: ON" ) : _( "Use silent: OFF" ) );
        nmenu.addentry( PALETTE_ALLOW_SLEEP, true, 'l',
                        guy.rules.has_flag( ally_rule::allow_sleep ) ?
                        _( "Allow sleep: ON" ) : _( "Allow sleep: OFF" ) );
        nmenu.addentry( PALETTE_FOLLOW_CLOSE, true, 'f',
                        guy.rules.has_flag( ally_rule::follow_close ) ?
                        _( "Follow close: ON" ) : _( "Follow close: OFF" ) );
        nmenu.addentry( PALETTE_ALLOW_BASH, true, 'b',
                        guy.rules.has_flag( ally_rule::allow_bash ) ?
                        _( "Allow bash: ON" ) : _( "Allow bash: OFF" ) );
        nmenu.addentry( PALETTE_ALLOW_PULP, true, 'p',
                        guy.rules.has_flag( ally_rule::allow_pulp ) ?
                        _( "Allow pulp: ON" ) : _( "Allow pulp: OFF" ) );
        nmenu.addentry( PALETTE_ALLOW_PICK_UP, true, 'u',
                        guy.rules.has_flag( ally_rule::allow_pick_up ) ?
                        _( "Allow pickup: ON" ) : _( "Allow pickup: OFF" ) );
        if( npc_list.size() > 1 ) {
            nmenu.addentry( PALETTE_COPY_RULES, true, 'y',
                            _( "Copy rules from another follower" ) );
        }
        nmenu.addentry( PALETTE_DONE, true, 'd', _( "Done" ) );
        nmenu.query();

        switch( nmenu.ret ) {
            case PALETTE_ENGAGEMENT:
                guy.rules.engagement = next_step( guy.rules.engagement, engagement_steps );
                guy.invalidate_range_cache();
                break;
            case PALETTE_AIM:
                guy.rules.aim = next_step( guy.rules.aim, aim_steps );
                guy.invalidate_range_cache();
                break;
            case PALETTE_CBM_RESERVE:
                guy.rules.cbm_reserve = next_step( guy.rules.cbm_reserve, cbm_reserve_steps );
                break;
            case PALETTE_CBM_RECHARGE:
                guy.rules.cbm_recharge = next_step( guy.rules.cbm_recharge, cbm_recharge_steps );
                break;
            case PALETTE_USE_GUNS:
                palette_toggle_rule( guy, ally_rule::use_guns );
                break;
            case PALETTE_USE_SILENT:
                palette_toggle_rule( guy, ally_rule::use_silent );
                break;
            case PALETTE_ALLOW_SLEEP:
                palette_toggle_rule( guy, ally_rule::allow_sleep );
                break;
            case PALETTE_FOLLOW_CLOSE:
                palette_toggle_rule( guy, ally_rule::follow_close );
                break;
            case PALETTE_ALLOW_BASH:
                palette_toggle_rule( guy, ally_rule::allow_bash );
                break;
            case PALETTE_ALLOW_PULP:
                palette_toggle_rule( guy, ally_rule::allow_pulp );
                break;
            case PALETTE_ALLOW_PICK_UP:
                palette_toggle_rule( guy, ally_rule::allow_pick_up );
                break;
            case PALETTE_COPY_RULES: {
                const auto is_other = [&guy]( const npc * p ) { return p != &guy; };
                const auto others = npc_list | std::views::filter( is_other )
                                    | std::ranges::to<std::vector>();
                const auto sel = pick_npc( others, _( "Copy rules from whom?" ), false );
                if( sel >= 0 ) {
                    guy.rules = others[sel]->rules;
                    guy.invalidate_range_cache();
                }
                break;
            }
            default:
                done = true;
                break;
        }
    }
}
