#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "cursesdef.h"
#include "type_id.h"

class faction;
class input_context;
class npc;

class faction_view
{
    public:
        faction_view();

        void refresh();
        void draw( const catacurses::window &w );
        auto handle( std::string action, input_context &ctxt, const catacurses::window &w,
                     bool modern ) -> bool;

    private:
        enum class tab_mode : int {
            TAB_FOLLOWERS = 0,
            TAB_OTHERFACTIONS,
            TAB_LORE,
            TAB_CREATURES,
            NUM_TABS,
            FIRST_TAB = 0,
            LAST_TAB = NUM_TABS - 1
        };

        std::vector<npc *> followers;
        std::vector<const faction *> valfac;
        npc *guy = nullptr;
        const faction *cur_fac = nullptr;
        bool interactable = false;
        bool radio_interactable = false;
        size_t active_vec_size = 0;

        std::vector<std::pair<snippet_id, std::string>> lore;
        std::pair<snippet_id, std::string> *snippet = nullptr;

        std::vector<mtype_id> creatures;
        mtype_id cur_creature = mtype_id::NULL_ID();

        tab_mode tab = tab_mode::FIRST_TAB;
        size_t selection = 0;
        std::optional<size_t> mouse_row;
};
