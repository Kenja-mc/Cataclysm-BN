#pragma once

#include <string>
#include <utility>
#include <vector>

#include "cursesdef.h"
#include "output.h"

class achievements_tracker;
class input_context;
class kill_tracker;
class stats_tracker;

std::string get_achievements_text( const achievements_tracker &achievements );
std::string get_scores_text( stats_tracker &stats );

constexpr auto wheel_text_lines = 3;

auto register_modern_mouse( input_context &ctxt ) -> void;
auto handle_text_view_mouse( scrolling_text_view &view, const input_context &ctxt,
                             const catacurses::window &w_view ) -> bool;

class scores_view
{
    public:
        scores_view( const achievements_tracker &achievements, stats_tracker &stats,
                     const kill_tracker &kills )
            : achievements_( achievements ), stats_( stats ), kills_( kills ) {}

        void draw( const catacurses::window &w );
        auto handle( std::string action, input_context &ctxt, const catacurses::window &w,
                     bool modern ) -> bool;

    private:
        enum class tab_mode {
            achievements,
            scores,
            kills,
            num_tabs,
            first_tab = achievements,
        };

        void prepare_view( const catacurses::window &w );
        auto tab_texts() const -> std::vector<std::string>;

        const achievements_tracker &achievements_;
        stats_tracker &stats_;
        const kill_tracker &kills_;
        tab_mode tab = tab_mode::first_tab;
        bool new_tab = true;
        catacurses::window w_view;
        scrolling_text_view view{ w_view };
        std::vector<std::pair<tab_mode, std::string>> tabs = {
            { tab_mode::achievements, _( "ACHIEVEMENTS" ) },
            { tab_mode::scores, _( "SCORES" ) },
            { tab_mode::kills, _( "KILLS" ) },
        };
};
