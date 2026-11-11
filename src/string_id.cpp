#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>
#include "string_id.h"

namespace
{
using InternMapType = std::unordered_map<std::string, int>;
using ReverseLookupVecType = std::vector<const std::string *>;

struct intern_state {
    std::shared_mutex mutex;
    InternMapType map;
    ReverseLookupVecType vec;
};
} // namespace

inline static intern_state &get_intern_state()
{
    static intern_state state{};
    return state;
}

template<typename S>
inline static int universal_string_id_intern( S &&s )
{
    auto &state = get_intern_state();
    {
        std::shared_lock<std::shared_mutex> lock( state.mutex );
        const auto found = state.map.find( s );
        if( found != state.map.end() ) {
            return found->second;
        }
    }
    std::unique_lock<std::shared_mutex> lock( state.mutex );
    const auto &pair = state.map.emplace( std::forward<S>( s ),
                                          static_cast<int>( state.vec.size() ) );
    if( pair.second ) { // inserted
        state.vec.push_back( &pair.first->first );
    }
    return pair.first->second;
}

int string_identity_static::string_id_intern( const std::string &s )
{
    return universal_string_id_intern( s );
}

int string_identity_static::string_id_intern( std::string &s )
{
    return universal_string_id_intern( s );
}

int string_identity_static::string_id_intern( std::string &&s )
{
    return universal_string_id_intern( std::move( s ) );
}

const std::string &string_identity_static::get_interned_string( int id )
{
    auto &state = get_intern_state();
    std::shared_lock<std::shared_mutex> lock( state.mutex );
    return *state.vec[id];
}

int string_identity_static::empty_interned_string()
{
    static int empty_string_id = string_id_intern( "" );
    return empty_string_id;
}
