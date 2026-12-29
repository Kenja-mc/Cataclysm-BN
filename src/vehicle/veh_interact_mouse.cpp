#include "veh_interact.h"
#include "../overmap/overmapbuffer.h"
#include "activity_handlers.h"
#include "character.h"
#include "character_functions.h"
#include "game.h"
#include "handle_liquid.h"
#include "map/map.h"
#include "math/point.h"
#include "messages.h"
#include "npc.h"
#include "options.h"
#include "output.h"
#include "string_input_popup.h"
#include "ui.h"
#include "ui_manager.h"
#include "veh_type.h"
#include "veh_utils.h"
#include "vehicle.h"
#include "vehicle_part.h"
#include "vehicle_selector.h"
#include "vpart_position.h"
#include <algorithm>
#include <memory>
#include <optional>
#include <string>

#if defined(TILES)
#    include "vehicle_preview.h"
#endif

auto veh_interact::modern_mouse() -> bool {
    return get_option<std::string>("CONTROL_SCHEME") == "modern";
}

auto veh_interact::mouse_input() -> bool {
    return main_context.get_raw_input().type == input_event_t::mouse;
}

auto veh_interact::mouse_cell(const catacurses::window &win) -> std::optional<point> {
    const auto mouse = main_context.get_coordinates(win);
    if (!mouse) { return std::nullopt; }
    const auto cell = mouse->xy().raw() + point(getmaxx(win), getmaxy(win)) / 2;
    if (cell.x < 0 || cell.y < 0 || cell.x >= getmaxx(win) || cell.y >= getmaxy(win)) {
        return std::nullopt;
    }
    return cell;
}

auto veh_interact::parts_row_at(point cell) const -> std::optional<int> {
    if (cpart < 0) { return std::nullopt; }
    const auto pl = veh->parts_at_relative(veh->part(cpart).mount, true);
    const auto max_y = getmaxy(w_parts) - 1;
    const auto top = parts_list_offset > 0 ? 1 : 0;
    const auto row = cell.y - top;
    if (row < 0 || cell.y >= max_y) { return std::nullopt; }
    const auto index = row + parts_list_offset;
    if (index < 0 || index >= static_cast<int>(pl.size())) { return std::nullopt; }
    return index;
}

auto veh_interact::click_vehicle_grid(point cell) -> void {
    auto mount_delta = point_rel_veh::zero();
#if defined(TILES)
    if (get_option<bool>("VEHICLE_EDIT_TILES") && is_draw_tiles_mode()) {
        if (!tile_preview) { return; }
        const auto delta = tile_preview->mount_delta_at(cell);
        if (!delta) { return; }
        mount_delta = *delta;
    } else
#endif
    {
        const auto center = point(getmaxx(w_disp) / 2, getmaxy(w_disp) / 2);
        mount_delta = point_rel_veh(cell - center).rotate(1);
    }
    move_cursor(tripoint_rel_veh(mount_delta, 0));
}

auto veh_interact::main_mouse_action(const std::string &action) -> std::string {
    if (!modern_mouse()) { return ""; }
    if (action == "SCROLL_UP" || action == "SCROLL_DOWN") {
        const auto delta = action == "SCROLL_UP" ? -1 : 1;
        if (mouse_cell(w_list)) {
            move_overview_line(delta);
        } else if (mouse_cell(w_parts)) {
            if (cpart >= 0) {
                parts_list_offset = std::clamp(
                    parts_list_offset + delta, 0,
                    std::max(0, static_cast<int>(parts_here.size()) - 1));
            }
        } else if (mouse_cell(w_msg)) {
            move_cursor(tripoint_rel_veh::zero(), delta);
        }
        return "";
    }
    if (action != "SELECT") { return ""; }
    if (const auto cell = mouse_cell(w_mode)) {
        if (cell->y == 0) {
            for (const click_span &span : mode_action_spans) {
                if (cell->x >= span.begin && cell->x < span.end) { return span.action; }
            }
        }
        return "";
    }
    if (const auto cell = mouse_cell(w_disp)) {
        click_vehicle_grid(*cell);
        return "";
    }
    if (const auto cell = mouse_cell(w_list)) {
        if (overview_hint_up_y && cell->y == *overview_hint_up_y) {
            move_overview_line(-1);
        } else if (overview_hint_down_y && cell->y == *overview_hint_down_y) {
            move_overview_line(1);
        } else if (cell->y >= 0 && cell->y < static_cast<int>(overview_row_at_y.size())) {
            const auto idx = overview_row_at_y[cell->y];
            if (idx >= 0 && idx < static_cast<int>(overview_opts.size())) {
                move_cursor(overview_opts[idx].part->mount - vehicle_cursor);
            }
        }
        return "";
    }
    if (const auto cell = mouse_cell(w_msg)) {
        if (msg_hint_up_y && cell->y == *msg_hint_up_y) {
            move_cursor(tripoint_rel_veh::zero(), -1);
        } else if (msg_hint_down_y && cell->y == *msg_hint_down_y) {
            move_cursor(tripoint_rel_veh::zero(), 1);
        }
        return "";
    }
    if (const auto cell = mouse_cell(w_parts)) {
        if (cpart < 0) { return ""; }
        if (parts_list_offset > 0 && cell->y == 0) {
            parts_list_offset--;
        } else {
            const auto max_y = getmaxy(w_parts) - 1;
            const auto top = parts_list_offset > 0 ? 1 : 0;
            if (cell->y == max_y
                && static_cast<int>(parts_here.size()) - parts_list_offset > max_y - top) {
                parts_list_offset++;
            }
        }
        return "";
    }
    return "";
}
