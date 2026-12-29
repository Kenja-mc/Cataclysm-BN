#pragma once

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "cursesdef.h"
#include "input.h"
#include "math/point.h"

class JsonIn;

class help
{
    public:
        void load();
        void display_help();

    private:
        void deserialize( JsonIn &jsin );
        void draw_menu( const catacurses::window &win, const std::optional<size_t> &selected );
        std::string get_note_colors();
        std::string get_dir_grid();

        std::map<int, std::pair<std::string, std::vector<std::string> > > help_texts;
        std::vector< std::vector<std::string> > hotkeys;
        std::vector<std::pair<point, int>> menu_rows;

        input_context ctxt;
};

help &get_help();

std::string get_hint();

std::string expand_key_tags( const std::string &text );


