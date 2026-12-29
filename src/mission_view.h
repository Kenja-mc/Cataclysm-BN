#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cursesdef.h"

class input_context;
class mission;

enum class mission_tab : int {
    TAB_ACTIVE = 0,
    TAB_COMPLETED,
    TAB_FAILED,
    NUM_TABS,
    FIRST_TAB = 0,
    LAST_TAB = NUM_TABS - 1
};

enum class mission_result {
    keep_open,
    close,
};

class missions_view
{
    public:
        void refresh();
        void draw( const catacurses::window &w, int entries_per_page );
        auto handle( std::string action, input_context &ctxt, const catacurses::window &w,
                     int entries_per_page, bool modern ) -> mission_result;

    private:
        mission_tab tab = mission_tab::FIRST_TAB;
        size_t selection = 0;
        std::vector<mission *> umissions;
        std::optional<size_t> mouse_row;
};
