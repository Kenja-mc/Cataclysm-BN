#include "game/panels_utility.h"

#include "catacharset.h"
#include "color.h"
#include "translations.h"

#include <unordered_map>

auto moon_phase_name(const moon_phase phase) -> std::string {
    switch (static_cast<int>(phase)) {
        case 0:
            return _("New moon");
        case 1:
            return _("Waxing crescent");
        case 2:
            return _("Half moon");
        case 3:
            return _("Waxing gibbous");
        case 4:
            return _("Full moon");
        case 5:
            return _("Waning gibbous");
        case 6:
            return _("Half moon");
        case 7:
            return _("Waning crescent");
        case 8:
            return _("Dark moon");
        default:
            return "";
    }
}

auto trunc_ellipse(const std::string& input, unsigned int trunc) -> std::string {
    if (utf8_width(input) > static_cast<int>(trunc)) {
        return utf8_truncate(input, trunc - 1) + "…";
    }
    return input;
}

auto color_compare_base(int base, int value) -> nc_color {
    if (base < value) {
        return c_green;
    } else if (value < base) {
        return c_red;
    } else {
        return c_white;
    }
}

auto value_trimmed(int value, int maximum) -> std::string {
    if (value > maximum) {
        return "++";
    } else {
        return std::to_string(value);
    }
}

auto focus_color(int focus) -> nc_color {
    if (focus < 25) {
        return c_red;
    } else if (focus < 50) {
        return c_light_red;
    } else if (focus < 75) {
        return c_yellow;
    } else if (focus < 100) {
        return c_light_gray;
    } else if (focus < 125) {
        return c_white;
    } else {
        return c_green;
    }
}
