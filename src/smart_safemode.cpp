#include "smart_safemode.h"

#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <ranges>
#include <string_view>
#include <tuple>
#include <vector>

#include "avatar.h"
#include "cached_options.h"
#include "calendar.h"
#include "coordinates.h"
#include "game_constants.h"
#include "map/legacy_pathfinding.h"
#include "map/map.h"
#include "mattack_actors.h"
#include "monster.h"
#include "mtype.h"
#include "options.h"

namespace
{

constexpr auto adjacent_only = std::array<std::string_view, 2> { "GRAB", "GRAB_DRAG" };

auto reaches_without_route( const mtype_special_attack &atk ) -> bool
{
    return dynamic_cast<const melee_actor *>( atk.get() ) == nullptr &&
           !std::ranges::contains( adjacent_only, std::string_view( atk->id ) );
}

struct reach_cache {
    time_point turn;
    std::map<std::tuple<const monster *, tripoint_bub_ms, tripoint_bub_ms,
        const pathfinding_settings *, int>, bool> answers;
};

auto cached_reach() -> reach_cache & // *NOPAD*
{
    static auto cache = reach_cache{};
    if( cache.turn != calendar::turn ) {
        cache = { .turn = calendar::turn, .answers = {} };
    }
    return cache;
}

auto reach_cache_mutex() -> std::mutex & // *NOPAD*
{
    static auto mutex = std::mutex{};
    return mutex;
}

auto route_reaches( const monster &mon, const avatar &you, const int proximity ) -> bool
{
    const auto &source_settings = mon.get_legacy_pathfinding_settings();
    const auto key = std::make_tuple( &mon, mon.bub_pos(), you.bub_pos(), &source_settings,
                                      proximity );
    {
        std::lock_guard<std::mutex> lock( reach_cache_mutex() );
        auto &answers = cached_reach().answers;
        if( const auto found = answers.find( key ); found != answers.end() ) {
            return found->second;
        }
    }
    auto settings = source_settings;
    settings.max_dist = 2 * proximity;
    settings.max_length = 4 * proximity;
    const auto reaches = !get_map().route( mon.bub_pos(), you.bub_pos(), settings ).empty();
    {
        std::lock_guard<std::mutex> lock( reach_cache_mutex() );
        cached_reach().answers.emplace( key, reaches );
    }
    return reaches;
}

auto proximity() -> int
{
    return safe_mode_proximity <= 0 ? g_max_view_distance : safe_mode_proximity;
}

auto answer_without_route( const monster &mon, avatar &you ) -> std::optional<bool>
{
    if( mon.is_fleeing( you ) ) {
        return false;
    }
    if( rl_dist( you.bub_pos(), mon.bub_pos() ) <= 1 ) {
        return true;
    }
    if( std::ranges::any_of( mon.type->special_attacks | std::views::values, reaches_without_route ) ) {
        return true;
    }
    if( mon.type->has_flag( MF_IMMOBILE ) || mon.type->speed <= 0 ) {
        return false;
    }
    if( rl_dist( you.bub_pos(), mon.bub_pos() ) > 2 * proximity() ) {
        return false;
    }
    return std::nullopt;
}

constexpr auto max_route_searches = 12;

auto group_threatens( const auto &mons, avatar &you ) -> bool
{
    if( !get_option<bool>( "SMART_SAFEMODE" ) ) {
        return !mons.empty();
    }
    auto need_route = std::array<const monster *, max_route_searches> {};
    auto route_count = 0;
    for( const auto *mon : mons ) {
        const auto answer = answer_without_route( *mon, you );
        if( answer == true ) {
            return true;
        }
        if( answer ) {
            continue;
        }
        if( route_count == max_route_searches ) {
            return true;
        }
        need_route[route_count++] = mon;
    }
    const auto candidates = need_route | std::views::take( route_count );
    return std::ranges::any_of( candidates, [&]( const monster * mon ) {
        return route_reaches( *mon, you, proximity() );
    } );
}

}

namespace smart_safemode
{

auto invalidate_reach_cache() -> void
{
    std::lock_guard<std::mutex> lock( reach_cache_mutex() );
    cached_reach().answers.clear();
}

auto threatens( const monster &mon, avatar &you ) -> bool
{
    return !get_option<bool>( "SMART_SAFEMODE" ) || can_reach_soon( mon, you );
}

auto can_reach_soon( const monster &mon, avatar &you ) -> bool
{
    const auto answer = answer_without_route( mon, you );
    return answer ? *answer : route_reaches( mon, you, proximity() );
}

auto any_threatens( const std::vector<const monster *> &mons, avatar &you ) -> bool
{
    return group_threatens( mons, you );
}

auto any_threatens( const std::vector<shared_ptr_fast<monster>> &mons, avatar &you ) -> bool
{
    const auto pointers = mons | std::views::transform( []( const auto & mon ) { return mon.get(); } );
    return group_threatens( pointers, you );
}

}
