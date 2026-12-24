#include "smart_safemode.h"

#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <ranges>
#include <set>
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

using tile_set = std::set<tripoint_bub_ms>;

struct player_enclosure {
    int failed_routes = 0;
    std::optional<tile_set> tiles;
};

struct reach_cache {
    time_point turn;
    std::map<std::tuple<const monster *, tripoint_bub_ms, tripoint_bub_ms,
        const pathfinding_settings *, int>, bool> answers;
    std::map<std::tuple<tripoint_bub_ms, const pathfinding_settings *, int>, player_enclosure>
    enclosures;
};

auto cached_reach() -> reach_cache & // *NOPAD*
{
    static auto cache = reach_cache{};
    if( cache.turn != calendar::turn ) {
        cache = { .turn = calendar::turn, .answers = {}, .enclosures = {} };
    }
    return cache;
}

auto reach_cache_mutex() -> std::mutex & // *NOPAD*
{
    static auto mutex = std::mutex{};
    return mutex;
}

constexpr auto desperate_bash_cost = 500;
constexpr auto max_enclosure_tiles = std::size_t{ 1024 };
constexpr auto failures_before_enclosure = 2;

auto route_can_enter( const map &here, const tripoint_bub_ms &p,
                      const pathfinding_settings &settings ) -> bool
{
    if( here.move_cost( p ) != 0 || here.veh_at( p ) ) {
        return true;
    }
    const auto &terrain = here.ter( p ).obj();
    if( ( settings.climb_cost > 0 && terrain.has_flag( TFLAG_CLIMBABLE ) ) ||
        ( settings.allow_open_doors && ( terrain.open || here.furn( p ).obj().open ) ) ) {
        return true;
    }
    const auto rating = here.bash_rating( settings.bash_strength, p );
    return rating > 1 || ( rating == 1 && settings.max_length >= desperate_bash_cost );
}

auto links_levels( const map &here, const tripoint_bub_ms &p ) -> bool
{
    const auto &terrain = here.ter( p ).obj();
    constexpr auto links = std::array{ TFLAG_GOES_DOWN, TFLAG_GOES_UP, TFLAG_RAMP, TFLAG_RAMP_UP,
                                       TFLAG_RAMP_DOWN, TFLAG_NO_FLOOR };
    return std::ranges::any_of( links, [&]( const auto flag ) { return terrain.has_flag( flag ); } );
}

auto find_enclosure( const tripoint_bub_ms &start,
                     const pathfinding_settings &settings ) -> std::optional<tile_set>
{
    const auto &here = get_map();
    auto seen = tile_set{ start };
    auto inside = tile_set{ start };
    auto frontier = std::vector<tripoint_bub_ms> { start };
    while( !frontier.empty() ) {
        const auto current = frontier.back();
        frontier.pop_back();
        if( inside.size() > max_enclosure_tiles || links_levels( here, current ) ) {
            return std::nullopt;
        }
        for( const auto &p : here.points_in_radius( current, 1 ) ) {
            if( seen.insert( p ).second && route_can_enter( here, p, settings ) ) {
                inside.insert( p );
                frontier.push_back( p );
            }
        }
    }
    return inside;
}

auto shut_out( const monster &mon, const avatar &you, const tile_set &inside ) -> bool
{
    return mon.bub_pos().z() == you.bub_pos().z() &&
    std::ranges::none_of( get_map().points_in_radius( mon.bub_pos(), 1 ), [&]( const auto & p ) {
        return inside.contains( p );
    } );
}

auto route_reaches( const monster &mon, const avatar &you, const int proximity ) -> bool
{
    const auto &source_settings = mon.get_legacy_pathfinding_settings();
    const auto key = std::make_tuple( &mon, mon.bub_pos(), you.bub_pos(), &source_settings,
                                      proximity );
    const auto enclosure_key = std::make_tuple( you.bub_pos(), &source_settings, proximity );
    {
        std::lock_guard<std::mutex> lock( reach_cache_mutex() );
        auto &cache = cached_reach();
        if( const auto found = cache.answers.find( key ); found != cache.answers.end() ) {
            return found->second;
        }
        const auto enclosure = cache.enclosures.find( enclosure_key );
        if( enclosure != cache.enclosures.end() && enclosure->second.tiles &&
            shut_out( mon, you, *enclosure->second.tiles ) ) {
            return false;
        }
    }
    auto settings = source_settings;
    settings.max_dist = 2 * proximity;
    settings.max_length = 4 * proximity;
    const auto reaches = !get_map().route( mon.bub_pos(), you.bub_pos(), settings ).empty();
    auto enclosure_due = false;
    {
        std::lock_guard<std::mutex> lock( reach_cache_mutex() );
        auto &cache = cached_reach();
        cache.answers.emplace( key, reaches );
        enclosure_due = !reaches &&
                        ++cache.enclosures[enclosure_key].failed_routes == failures_before_enclosure;
    }
    if( enclosure_due ) {
        auto tiles = find_enclosure( you.bub_pos(), settings );
        std::lock_guard<std::mutex> lock( reach_cache_mutex() );
        cached_reach().enclosures[enclosure_key].tiles = std::move( tiles );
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
    auto &cache = cached_reach();
    cache.answers.clear();
    cache.enclosures.clear();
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
