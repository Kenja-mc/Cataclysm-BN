#include "auto_explore.h"

#include <algorithm>
#include <optional>
#include <ranges>
#include <vector>

#include "avatar.h"
#include "creature.h"
#include "game.h"
#include "game_constants.h"
#include "math/line.h"
#include "map/map.h"
#include "messages.h"
#include "monster.h"
#include "math/point.h"
#include "smart_safemode.h"
#include "translations.h"
#include "trap.h"

namespace auto_explore
{
namespace
{

auto blocked( map &here, const avatar &you, const tripoint_bub_ms &p ) -> bool
{
    if( !here.passable( p ) || here.dangerous_field_at( p ) ) {
        return true;
    }
    const auto &tr = here.tr_at( p );
    return !tr.is_null() && !tr.is_benign() && ( you.knows_trap( p ) || tr.can_see( p, you ) );
}

auto default_known( const avatar &you, const tripoint_bub_ms &p ) -> bool
{
    return you.sees( p ) || you.has_memorized_tile_for_autodrive( bub_to_abs( p ) );
}

auto is_closed_door( const map &here, const tripoint_bub_ms &p ) -> bool
{
    return !here.passable( p ) && here.has_flag( "DOOR", p );
}

struct survey {
    std::vector<tripoint_bub_ms> frontiers;
    std::optional<tripoint_bub_ms> closed_door;
};

auto survey_from( const frontier_options &opts, const size_t count ) -> survey
{
    auto &here = opts.here;
    const auto &you = opts.you;
    const auto known = [&]( const tripoint_bub_ms & p ) { return opts.is_known ? opts.is_known( p ) : default_known( you, p ); };

    const auto start = you.bub_pos();
    const auto side = 2 * opts.max_dist + 1;
    auto visited = std::vector<bool>( static_cast<size_t>( side * side ), false );
    const auto index = [&]( const tripoint_bub_ms & p ) { return static_cast<size_t>( ( p.y() - start.y() + opts.max_dist ) * side + ( p.x() - start.x() + opts.max_dist ) ); };

    auto result = survey{};
    auto doors = std::vector<tripoint_bub_ms>();
    auto queue = std::vector<tripoint_bub_ms> { start };
    visited[index( start )] = true;
    for( auto head = size_t{ 0 }; head < queue.size() && result.frontiers.size() < count; ++head ) {
        const auto cur = queue[head];
        auto touches_unknown = false;
        for( const tripoint &delta : eight_horizontal_neighbors ) {
            const auto next = cur + delta;
            if( !here.inbounds( next ) ) {
                continue;
            }
            touches_unknown = touches_unknown || !known( next );
            if( square_dist( start, next ) > opts.max_dist || visited[index( next )] || !known( next ) ) {
                continue;
            }
            if( blocked( here, you, next ) ) {
                if( is_closed_door( here, next ) ) {
                    doors.push_back( next );
                }
                continue;
            }
            visited[index( next )] = true;
            queue.push_back( next );
        }
        if( touches_unknown && cur != start ) {
            result.frontiers.push_back( cur );
        }
    }
    const auto leads_further = [&]( const tripoint_bub_ms & door ) {
        return std::ranges::any_of( eight_horizontal_neighbors, [&]( const tripoint & delta ) {
            const auto beyond = door + delta;
            return here.inbounds( beyond ) && square_dist( start, beyond ) <= opts.max_dist &&
                   !visited[index( beyond )] && ( !known( beyond ) || !blocked( here, you, beyond ) );
        } );
    };
    if( const auto door = std::ranges::find_if( doors, leads_further ); door != doors.end() ) {
        result.closed_door = *door;
    }
    return result;
}

}

auto frontiers( const frontier_options &opts, const size_t count ) -> std::vector<tripoint_bub_ms>
{
    return survey_from( opts, count ).frontiers;
}

auto nearest_frontier( const frontier_options &opts ) -> std::optional<tripoint_bub_ms>
{
    const auto found = frontiers( opts, 1 );
    return found.empty() ? std::nullopt : std::optional( found.front() );
}

auto set_route_to_frontier( const frontier_options &opts ) -> bool
{
    auto &you = opts.you;
    constexpr auto attempts = size_t{ 8 };
    const auto taken = [&you]( const tripoint_bub_ms & p ) {
        const auto *critter = g->critter_at<Creature>( p, true );
        return critter != nullptr && you.sees( *critter );
    };
    for( const auto &target : frontiers( opts, attempts ) ) {
        if( taken( target ) ) {
            continue;
        }
        const auto route = opts.here.route( you.bub_pos(), target, you.get_legacy_pathfinding_settings(),
                                            you.get_legacy_path_avoid() );
        if( !route.empty() ) {
            you.set_destination( route );
            return true;
        }
    }
    return false;
}

auto handle( avatar &you ) -> void
{
    const auto hostiles = you.get_hostile_creatures( g_max_view_distance );
    const auto as_monster = []( const Creature * cr ) { return dynamic_cast<const monster *>( cr ); };
    const auto monsters = hostiles | std::views::transform( as_monster ) |
                          std::ranges::to<std::vector>();
    const auto survivor = std::ranges::contains( monsters, nullptr );
    if( survivor || smart_safemode::any_threatens( monsters, you ) ) {
        add_msg( m_info, _( "You can't explore with enemies in sight." ) );
        return;
    }
    const auto opts = frontier_options{ .you = you, .here = get_map(), .is_known = {} };
    if( set_route_to_frontier( opts ) ) {
        return;
    }
    const auto door = survey_from( opts, 1 ).closed_door;
    if( !door ) {
        add_msg( m_info, _( "Nothing left to explore nearby." ) );
        return;
    }
    const auto side = direction_name( direction_from( you.bub_pos(), *door ) );
    add_msg( m_info, _( "Nothing left to explore nearby without opening the closed door to the %s." ),
             side );
}

}
