#pragma once

#include <string>
#include <vector>

class npc;

using npc_picker = auto( * )( const std::vector<npc *> &npc_list, const std::string &prompt,
                              bool everyone ) -> int;

auto follower_command_palette( const std::vector<npc *> &npc_list, npc_picker pick_npc ) -> void;
