import json
import re
import time
from pathlib import Path
from tempfile import TemporaryDirectory

from aim_reticle import action_clock
from helpers import HELPERS, arena, bub_pos, count_at, count_carried, empty_inventory, settle, spawn, wait_until
from inventory_mouse import row_of
from playtest import start_tutorial
from tmux_game import Game


SNIPPETS = {entry["id"]: entry["text"]
            for group in json.loads(Path("data/json/snippets/tutorial.json").read_text())
            for entry in group["text"]}
LESSON_NAMES = [name for name in SNIPPETS if not name.endswith("_MODERN")]

TUTORIAL_OPTIONS = {
    "CONTROL_SCHEME": "modern", "SAFEMODE": "false", "SHOW_WELCOME": "false",
    "SHOW_TIPS": "false", "CONTEXTUAL_INTERACT": "true", "MOUSE_MOVE": "false",
    "AUTOSELECT_SINGLE_VALID_TARGET": "false",
}

TUTORIAL_HELPERS = HELPERS + (
    " function tutorial_tp(x,y,z) local p=TripointAbsMs.new(1200+x,1200+y,z or 0) "
    "local b=M:abs_to_bub(p) gapi.get_avatar():set_pos_ms(b) out('ok') end "
)


def _lesson_line(lesson, scheme):
    modern = lesson + "_MODERN"
    source = SNIPPETS[modern if scheme == "modern" and modern in SNIPPETS else lesson]
    plain = re.sub(r"</?color[^>]*>", "", source).split("<press_", 1)[0]
    plain = re.sub(r"<[^>]+>", "", plain)
    lines = [line.strip() for line in plain.split("\n") if line.strip()]
    line = lines[0] if lines else ""
    if len(line) < 20:
        plain = re.sub(r"</?color[^>]*>", "", source)
        line = next(line.strip() for line in plain.split("\n") if line.strip())
    return line


def _build_lesson_prefixes(scheme):
    lines = {name: _lesson_line(name, scheme) for name in LESSON_NAMES}
    prefixes = {}
    for name, line in lines.items():
        others = [other for other_name, other in lines.items() if other_name != name]
        prefix = None
        for size in range(20, min(len(line), 70) + 1):
            candidate = line[:size].rstrip()
            if candidate and all(candidate not in other for other in others):
                prefix = candidate
                break
        prefixes[name] = prefix or line[:40].rstrip()
    return prefixes


LESSON_PREFIXES = {scheme: _build_lesson_prefixes(scheme) for scheme in ("modern", "classic")}


def lesson_prefix(lesson, scheme):
    return LESSON_PREFIXES[scheme][lesson]


def lesson(game, name, scheme):
    game.wait_for(lesson_prefix(name, scheme))
    screen = game.screen()
    assert "<press_" not in screen and "(unbound)" not in screen and "Unbound" not in screen, \
        "tutorial routes must expand to usable input or menus:\n" + screen
    return screen


def close_lesson(game, name, scheme):
    game.keys("space", delay=0.2)
    game.wait_gone(lesson_prefix(name, scheme))


def close_any_lesson(game, scheme):
    for _ in range(8):
        screen = game.screen()
        found = next((name for name in LESSON_NAMES if lesson_prefix(name, scheme) in screen),
                     None)
        if found is None:
            return
        close_lesson(game, found, scheme)
    raise AssertionError("too many tutorial popups still open:\n" + game.screen())


def initial_lessons(game, scheme):
    start_tutorial(game)
    if lesson_prefix("LESSON_INTRO", scheme) not in game.screen():
        game.keys("x" if scheme == "modern" else ".", delay=0)
    lesson(game, "LESSON_INTRO", scheme)
    close_lesson(game, "LESSON_INTRO", scheme)
    movement = lesson(game, "LESSON_MOVE", scheme)
    for key in ("w", "a", "s", "d") if scheme == "modern" else ("k", "h", "j", "l"):
        assert re.search(r"\b" + key + r"\b", movement), \
            "the lesson must name the active scheme's movement keys:\n" + movement
    close_lesson(game, "LESSON_MOVE", scheme)
    return movement


def open_pickup_menu(game, scheme, item):
    game.keys("C-g" if scheme == "modern" else ",", delay=0)
    game.wait_for(item)
    game.wait_for("Select all")
    game.wait_for("Confirm Choice")


def lesson_after_turn(game, name, scheme):
    deadline = time.time() + 1.0
    while time.time() < deadline:
        if lesson_prefix(name, scheme) in game.screen():
            break
        time.sleep(0.1)
    else:
        game.keys("x" if scheme == "modern" else ".", delay=0.25)
    return lesson(game, name, scheme)


def exercise_initial_and_door_lessons(scheme):
    game = Game(name="bn-e2e-tutorial-" + scheme, cols=174, rows=45, options={
        "CONTROL_SCHEME": scheme, "SAFEMODE": "false", "SHOW_WELCOME": "false",
        "SHOW_TIPS": "false", "CONTEXTUAL_INTERACT": "true", "MOUSE_MOVE": "false",
        "AUTOSELECT_SINGLE_VALID_TARGET": "false"})
    try:
        initial_lessons(game, scheme)
        game.define_lua(HELPERS)
        move = "d" if scheme == "modern" else "l"
        position = bub_pos(game)
        game.keys(move, delay=0.2)
        assert wait_until(lambda: bub_pos(game) != position, 10), \
            "the movement lesson's ordinary movement key must really move:\n" + game.screen()
        assert bub_pos(game) == (position[0] + 1, position[1], position[2]), \
            "one press must move exactly one tile east:\n" + game.screen()
        game.keys(move, delay=0.25)
        looking = lesson(game, "LESSON_LOOK", scheme)
        if scheme == "modern":
            assert re.search(r"\bW\b", looking) and "right-click" in looking and "Escape" in looking, \
                looking
        else:
            assert ";" in looking and "right-click" not in looking, looking
        close_lesson(game, "LESSON_LOOK", scheme)
        game.keys(move, delay=0.3)
        opening = lesson(game, "LESSON_OPEN", scheme)
        key = "Space" if scheme == "modern" else "o"
        assert re.search(r"\b" + key + r"\b", opening), opening
        close_lesson(game, "LESSON_OPEN", scheme)
        position, clock = bub_pos(game), action_clock(game)
        if scheme == "modern":
            x, y = game.find("@")
            game.click(x + 1, y)
            closing = lesson(game, "LESSON_CLOSE", scheme)
            assert re.search(r"\bSpace\b", closing), closing
            close_lesson(game, "LESSON_CLOSE", scheme)
            assert game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_o"]
            assert bub_pos(game) == position and action_clock(game) > clock
            x, y = game.find("@")
            game.click(x + 1, y, button=2)
            game.wait_for("Interact with the")
            game.keys("Escape", delay=0.2)
            game.wait_gone("Interact with the")
            clock = action_clock(game)
            x, y = game.find("@")
            game.click(x + 1, y)
            smash = lesson_after_turn(game, "LESSON_SMASH", scheme)
            assert "right-click" in smash and re.search(r"\bf\b", smash), smash
            close_lesson(game, "LESSON_SMASH", scheme)
            assert game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_c"]
            assert bub_pos(game) == position and action_clock(game) > clock
            clock = action_clock(game)
            game.keys("space", delay=0.3)
            assert game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_o"]
            game.keys("space", delay=0.3)
            assert game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_c"]
            assert bub_pos(game) == position and action_clock(game) > clock
            close_any_lesson(game, scheme)
        else:
            game.keys("o", "l", delay=0.2)
            closing = lesson(game, "LESSON_CLOSE", scheme)
            assert re.search(r"\bc\b", closing), closing
            close_lesson(game, "LESSON_CLOSE", scheme)
            assert game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_o"]
            assert bub_pos(game) == position and action_clock(game) > clock
            clock = action_clock(game)
            game.keys("c", "l", delay=0.2)
            smash = lesson_after_turn(game, "LESSON_SMASH", scheme)
            assert re.search(r"\bs\b", smash), smash
            close_lesson(game, "LESSON_SMASH", scheme)
            assert game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_c"]
            assert bub_pos(game) == position and action_clock(game) > clock
        return game
    except BaseException:
        game.close()
        raise


def exercise_container_ammo_lesson(game, scheme, spare_capacity):
    empty_inventory(game)
    arena(game)
    capacity = int(game.lua(
        "local a=gapi.get_avatar() "
        "TUTORIAL_AMMO_POUCH=a:create_item(ItypeId.new('ammo_pouch'),-1) "
        "local capacity=TUTORIAL_AMMO_POUCH:ammo_capacity(false) "
        f"TUTORIAL_AMMO_POUCH:add_item_with_id(ItypeId.new('9mm'),capacity-{spare_capacity}) "
        "M:create_item_at(here(0,0),ItypeId.new('9mm'),3) out(capacity)")[0])
    assert capacity > spare_capacity
    open_pickup_menu(game, scheme, "9mm")
    game.keys("Escape", delay=0.2)
    game.wait_gone("Select all")
    assert lesson_prefix("LESSON_GOT_AMMO", scheme) not in game.screen()
    assert game.lua("out(TUTORIAL_AMMO_POUCH:ammo_remaining())") == [str(capacity - spare_capacity)]
    assert count_carried(game, "9mm") == capacity - spare_capacity
    open_pickup_menu(game, scheme, "9mm")
    game.keys(",", "Enter", delay=0.2)
    lesson(game, "LESSON_GOT_AMMO", scheme)
    close_lesson(game, "LESSON_GOT_AMMO", scheme)
    time.sleep(0.2)
    close_any_lesson(game, scheme)
    game.wait_gone("Select all")
    assert game.lua("out(TUTORIAL_AMMO_POUCH:ammo_remaining())") == [str(capacity)]
    assert count_carried(game, "9mm") == capacity - spare_capacity + 3, \
        "full and partial container transfers must preserve the real acquired charges"
    assert game.lua("out(#M:get_items_at(here(0,0)))") == ["0"]


def test_tutorial_lessons_supply_what_they_promise(_g):
    for name, text in SNIPPETS.items():
        for match in re.finditer(r"<press_", text):
            assert text.find(">", match.end()) > match.end(), f"{name}: malformed key tag"
    assert "<press_LEVEL_DOWN>" in SNIPPETS["LESSON_STAIRS"]
    assert "<press_LEVEL_UP>" in SNIPPETS["LESSON_STAIRS"]
    assert "<press_LEVEL_UP>" in SNIPPETS["LESSON_DARK_NO_FLASH"]
    assert "<press_fire>" in SNIPPETS["LESSON_GUN_FIRE"]
    assert "'<'" not in SNIPPETS["LESSON_GUN_FIRE"] and "'>'" not in SNIPPETS["LESSON_GUN_FIRE"]
    for lesson_id in ("LESSON_GUN_FIRE", "LESSON_GUN_FIRE_MODERN"):
        assert "<press_FIRE:TARGET>" in SNIPPETS[lesson_id], lesson_id
        assert "<press_NEXT_TARGET:TARGET>" in SNIPPETS[lesson_id], lesson_id
        assert "<press_QUIT:TARGET>" in SNIPPETS[lesson_id], lesson_id
        assert "<press_fire>" in SNIPPETS[lesson_id], lesson_id
    assert "<press_force_melee>" in SNIPPETS["LESSON_GUN_FIRE_MODERN"]
    assert "<press_select_fire_mode>" not in SNIPPETS["LESSON_GUN_FIRE_MODERN"]
    assert "<press_player_data>" in SNIPPETS["LESSON_WORE_STORAGE"]
    assert "<press_player_data>" in SNIPPETS["LESSON_WORE_MASK"]
    assert "press @" not in SNIPPETS["LESSON_WORE_STORAGE"] + SNIPPETS["LESSON_WORE_MASK"]
    assert "escape key" not in SNIPPETS["LESSON_GUN_FIRE"]
    assert "Esc to cancel" not in SNIPPETS["LESSON_GUN_FIRE_MODERN"]
    for snippet_id in ("LESSON_LOOK_MODERN", "LESSON_SMASH_MODERN", "LESSON_WINDOW_MODERN"):
        assert "<press_look>" in SNIPPETS[snippet_id], snippet_id
        assert "hold Shift" not in SNIPPETS[snippet_id], snippet_id
    assert "numpad work too" not in SNIPPETS["LESSON_MOVE"]
    assert "numpad works too" not in SNIPPETS["LESSON_MOVE_MODERN"]
    assert "LESSON_GOT_WEAPON_ALONE" not in SNIPPETS
    assert "LESSON_GOT_WEAPON_ALONE_MODERN" not in SNIPPETS
    for weapon_id in ("LESSON_GOT_WEAPON", "LESSON_GOT_WEAPON_MODERN"):
        assert "zombie" not in SNIPPETS[weapon_id].lower(), weapon_id
    for inventory_id in ("LESSON_INVENTORY", "LESSON_INVENTORY_MODERN"):
        assert "only your worn clothes" not in SNIPPETS[inventory_id], inventory_id
    for water_id in ("LESSON_PICKUP_WATER", "LESSON_PICKUP_WATER_MODERN"):
        assert "Dispense or dump clean water" in SNIPPETS[water_id], water_id
    assert "or <press_fire> again" not in SNIPPETS["LESSON_REACH_ATTACK"]
    assert "press .." not in SNIPPETS["LESSON_PICKUP"]
    game = Game(name="bn-e2e-tutorial-supplies", cols=174, rows=45, options=TUTORIAL_OPTIONS)
    try:
        initial_lessons(game, "modern")
        game.define_lua(HELPERS)
        found, charge = game.lua(
            "local n=0 local c=0 "
            "for _,it in pairs(M:get_items_at(here(3,13))) do "
            "if it:get_type():str()=='flashlight' then n=n+1 "
            "elseif it:get_type():str()=='light_battery_cell' then c=it:ammo_remaining() end end "
            "out(n,c)")[0].split(",")
        assert found == "1" and int(charge) >= 100, \
            f"the tutorial rack must supply a flashlight and a charged cell (found {found}, charge {charge})"
        empty_inventory(game)
        assert game.lua("M:clear_items_at(here(0,0)) out('ok')") == ["ok"]
        spawn(game, 0, 0, "machete")
        assert count_carried(game, "machete") == 0 and count_at(game, 0, 0, "machete") == 1
        game.keys("g", delay=0)
        weapon = lesson(game, "LESSON_GOT_WEAPON", "modern")
        assert "zombie" not in weapon.lower(), weapon
        close_lesson(game, "LESSON_GOT_WEAPON", "modern")
        assert count_carried(game, "machete") == 1, "the real melee pickup must finish"
        assert game.lua("out(#M:get_items_at(here(0,0)))") == ["0"]
        zombies = int(game.lua(
            "local n=0 local c=gapi.get_avatar():get_pos_ms() "
            "for _,m in ipairs(gapi.get_all_monsters()) do "
            "if m:get_type():str()=='mon_zombie' then local p=m:get_pos_ms() "
            "if math.abs(p.x-c.x)<=8 and math.abs(p.y-c.y)<=8 then n=n+1 end end end out(n)")[0])
        assert zombies == 0, "the weapon lesson must not announce or spawn a zombie"
    finally:
        game.close()


def test_modern_tutorial_routes_are_reachable(_g):
    game = exercise_initial_and_door_lessons("modern")
    try:
        arena(game)
        spawn(game, 0, 0, "flashlight")
        assert game.lua("for _,it in pairs(M:get_items_at(here(0,0))) do "
                        "it:ammo_set(ItypeId.new('battery'),100) end out('ok')") == ["ok"]
        open_pickup_menu(game, "modern", "flashlight")
        game.keys("Escape", delay=0)
        game.wait_gone("Select all")
        assert count_carried(game, "flashlight") == 0 and count_at(game, 0, 0, "flashlight") == 1
        assert lesson_prefix("LESSON_GOT_TOOL", "modern") not in game.screen()
        open_pickup_menu(game, "modern", "flashlight")
        game.keys(",", "g", delay=0.2)
        tool = lesson(game, "LESSON_GOT_TOOL", "modern")
        assert "→" in tool and "item" in tool and "Activate" in tool, \
            "an unbound apply key must teach the existing item action route:\n" + tool
        close_lesson(game, "LESSON_GOT_TOOL", "modern")
        assert count_carried(game, "flashlight") == 1
        assert count_at(game, 0, 0, "flashlight") == 0
        game.keys("i", delay=0.2)
        game.wait_for("Item hotkeys assigned")
        game.wait_for("flashlight")
        game.click(*row_of(game, "flashlight"), button=2)
        game.wait_for("Activate")
        game.keys("A", delay=0.2)
        game.wait_gone("Item hotkeys assigned")
        game.wait_gone("Activate")
        assert wait_until(lambda: game.lua(
            "local active=false for _,it in ipairs(gapi.get_avatar():all_items(false)) do "
            "if it:get_type():str()=='flashlight_on' then active=it:is_active() end end out(active)") == ["true"]), \
            "the tutorial's inventory activation route must turn the real light on:\n" + game.screen()
        exercise_container_ammo_lesson(game, "modern", spare_capacity=1)
    finally:
        game.close()


def test_classic_tutorial_preserves_classic_controls(_g):
    game = exercise_initial_and_door_lessons("classic")
    try:
        exercise_container_ammo_lesson(game, "classic", spare_capacity=3)
    finally:
        game.close()


def write_user_bindings(directory, rows):
    config = directory / "config"
    config.mkdir(parents=True, exist_ok=True)
    (config / "keybindings.json").write_text(json.dumps(rows))


def test_tutorial_move_names_replaced_binding(_g):
    with TemporaryDirectory(prefix="bn-e2e-tutorial-key-") as directory:
        userdir = Path(directory)
        write_user_bindings(userdir, [{
            "type": "keybinding", "id": "UP", "category": "DEFAULTMODE",
            "bindings": [{"input_method": "keyboard", "key": "j"}],
        }])
        game = Game(name="bn-e2e-tutorial-move-key", cols=174, rows=45,
                    userdir=userdir, owns_userdir=True, options=TUTORIAL_OPTIONS)
        try:
            start_tutorial(game)
            if lesson_prefix("LESSON_INTRO", "modern") not in game.screen():
                game.keys("x", delay=0)
            lesson(game, "LESSON_INTRO", "modern")
            close_lesson(game, "LESSON_INTRO", "modern")
            movement = lesson(game, "LESSON_MOVE", "modern")
            assert re.search(r"\bj\b", movement), \
                "the lesson must name the key the player bound for north:\n" + movement
            assert not re.search(r"\bw\b", movement), \
                "the replaced shipped default must not be named:\n" + movement
            close_lesson(game, "LESSON_MOVE", "modern")
            game.define_lua(HELPERS)
            position = bub_pos(game)
            game.keys("j", delay=0.2)
            assert wait_until(lambda: bub_pos(game) == (position[0], position[1] - 1, position[2]), 10), \
                "the bound key must really move the character north:\n" + game.screen()
        finally:
            game.close()


def test_tutorial_names_action_key_rebound_during_play(_g):
    game = Game(name="bn-e2e-tutorial-live-key", cols=174, rows=45, options=TUTORIAL_OPTIONS)
    try:
        initial_lessons(game, "modern")
        game.define_lua(HELPERS)
        empty_inventory(game)
        assert game.lua("M:clear_items_at(here(0,0)) out('ok')") == ["ok"]
        game.keys("?", delay=0.8)
        game.wait_for("Keybindings")
        for ch in "apply":
            game.keys(ch, delay=0.2)
        game.wait_for("Apply or Use Item")
        game.keys("+", delay=0.5)
        game.wait_for("a Apply or Use Item")
        game.keys("a", delay=0.5)
        game.wait_for("New key for")
        game.keys("y", delay=0.4)
        game.keys("Escape", delay=0.5)
        game.wait_for("Save changes?")
        game.keys("y", "Enter", delay=0.6)
        game.wait_gone("Keybindings")
        spawn(game, 0, 0, "flashlight")
        game.keys("g", delay=0)
        tool = lesson(game, "LESSON_GOT_TOOL", "modern")
        assert "use y" in tool, \
            "the lesson must name the key bound during play:\n" + tool
        assert "→ item" not in tool, \
            "a bound action must not fall back to the menu route:\n" + tool
        close_lesson(game, "LESSON_GOT_TOOL", "modern")
        game.keys("y", delay=0.6)
        game.wait_for("Use item")
        game.wait_for("flashlight")
        game.keys("Escape", delay=0.4)
    finally:
        game.close()


def test_tutorial_unbound_action_shows_reachable_route(_g):
    with TemporaryDirectory(prefix="bn-e2e-tutorial-unbound-") as directory:
        userdir = Path(directory)
        write_user_bindings(userdir, [{
            "type": "keybinding", "id": "wield", "category": "DEFAULTMODE",
            "bindings": [], "is_deleted": True,
        }])
        game = Game(name="bn-e2e-tutorial-unbound", cols=174, rows=45,
                    userdir=userdir, owns_userdir=True, options=TUTORIAL_OPTIONS)
        try:
            initial_lessons(game, "modern")
            game.define_lua(HELPERS)
            empty_inventory(game)
            assert game.lua("M:clear_items_at(here(0,0)) out('ok')") == ["ok"]
            spawn(game, 0, 0, "machete")
            game.keys("g", delay=0)
            weapon = lesson(game, "LESSON_GOT_WEAPON", "modern")
            assert re.search(r"i → item →", weapon) and "Wield" in weapon, \
                "an unbound wield key must teach the item panel route:\n" + weapon
            assert not re.search(r"\bv\b", weapon), \
                "the cleared shipped default must not be named:\n" + weapon
            assert "zombie" not in weapon.lower(), weapon
            close_lesson(game, "LESSON_GOT_WEAPON", "modern")
        finally:
            game.close()


def lesson_popup(screen, prefix):
    lines = screen.splitlines()
    message_line = next((i for i, line in enumerate(lines) if prefix in line), None)
    assert message_line is not None, screen
    content_start = lines[message_line].index(prefix)
    left = lines[message_line].rindex("│", 0, content_start)
    start = message_line
    while start > 0 and lines[start][left:left + 1] != "╭":
        start -= 1
    right = lines[start].index("╮", left)
    end = start
    while end < len(lines) and lines[end][left:left + 1] != "╰":
        end += 1
    return "\n".join(line[left + 1:right] for line in lines[start:end + 1])


def test_tutorial_room_lessons_trigger(_g):
    game = Game(name="bn-e2e-tutorial-rooms", cols=174, rows=45, options=TUTORIAL_OPTIONS)
    try:
        initial_lessons(game, "modern")
        game.define_lua(TUTORIAL_HELPERS)
        stops = [
            ("LESSON_LOOK", 4, 2, 0),
            ("LESSON_OPEN", 5, 2, 0),
            ("LESSON_MOVEMENT_MODES", 11, 2, 0),
            ("LESSON_PICKUP", 18, 2, 0),
            ("LESSON_WINDOW", 21, 4, 0),
            ("LESSON_MONSTER_SIGHTED", 21, 7, 0),
            ("LESSON_EXAMINE", 18, 11, 0),
            ("LESSON_REACH_ATTACK", 17, 12, 0),
            ("LESSON_HOLSTERS_WEAR", 18, 14, 0),
            ("LESSON_GUN_LOAD", 18, 18, 0),
            ("LESSON_INVENTORY", 10, 21, 0),
            ("LESSON_FLASHLIGHT", 7, 15, 0),
            ("LESSON_STAIRS", 4, 15, 0),
            ("LESSON_BUTCHER", 14, 5, 0),
            ("LESSON_CRAFTING_FOOD", 12, 7, 0),
            ("LESSON_CONSTRUCTION", 5, 6, 0),
            ("LESSON_PAIN", 5, 10, 0),
            ("LESSON_ACT_BUBBLEWRAP", 10, 12, 0),
            ("LESSON_THROWING", 13, 11, 0),
            ("LESSON_FINALE", 8, 7, 0),
        ]
        for name, x, y, z in stops:
            assert game.lua(f"tutorial_tp({x},{y},{z})") == ["ok"]
            time.sleep(0.1)
            game.keys("x", delay=0.3)
            lesson(game, name, "modern")
            close_lesson(game, name, "modern")
            close_any_lesson(game, "modern")
        assert game.lua("tutorial_tp(5,15,-1)") == ["ok"]
        game.keys("x", delay=0.3)
        lesson(game, "LESSON_DARK_NO_FLASH", "modern")
        close_lesson(game, "LESSON_DARK_NO_FLASH", "modern")
        lesson(game, "LESSON_INTERACT", "modern")
        close_lesson(game, "LESSON_INTERACT", "modern")
        assert game.lua("tutorial_tp(7,15,-1)") == ["ok"]
        game.keys("x", delay=0.3)
        lesson(game, "LESSON_PICKUP_WATER", "modern")
        close_lesson(game, "LESSON_PICKUP_WATER", "modern")
        assert game.lua("tutorial_tp(9,10,-1)") == ["ok"]
        game.keys("x", delay=0.3)
        lesson(game, "LESSON_REMOTE_USE", "modern")
        close_lesson(game, "LESSON_REMOTE_USE", "modern")
    finally:
        game.close()


def test_tutorial_dispenser_and_remote_reload(_g):
    game = Game(name="bn-e2e-tutorial-dispenser", cols=174, rows=45, options=TUTORIAL_OPTIONS)
    try:
        initial_lessons(game, "modern")
        game.define_lua(TUTORIAL_HELPERS)
        assert game.lua("gapi.get_avatar():create_item(ItypeId.new('bottle_plastic'),-1) out('ok')") == ["ok"]
        assert game.lua("tutorial_tp(7,15,-1)") == ["ok"]
        game.keys("x", delay=0.3)
        close_any_lesson(game, "modern")
        game.keys("d", delay=0.3)
        close_any_lesson(game, "modern")
        game.keys("space", delay=0.3)
        game.wait_for("Dispense or dump clean water")
        game.keys("1", delay=0.3)
        game.wait_for("Pour into a container")
        game.keys("c", delay=0.3)
        game.wait_for("plastic bottle")
        game.keys("Enter", delay=0.5)
        assert game.lua(
            "local ok=false for _,it in ipairs(gapi.get_avatar():all_items(false)) do "
            "if it:get_type():str()=='bottle_plastic' then "
            "ok=it:has_item_with_id(ItypeId.new('water_clean')) end end out(ok)") == ["true"], \
            "the dispenser must fill the plastic bottle"
        assert game.lua("tutorial_tp(7,8,-1)") == ["ok"]
        game.keys("x", delay=0.3)
        close_any_lesson(game, "modern")
        game.keys("a", delay=0.3)
        game.keys("r", delay=0.4)
        game.wait_for("Reload item")
        game.wait_for("gasoline lantern")
        game.keys("space", delay=0.5)
        game.wait_for("You reload the gasoline lantern")
        assert game.lua(
            "local r=0 for _,it in pairs(M:get_items_at(here(-1,0))) do "
            "if it:get_type():str()=='gasoline_lantern' then r=it:ammo_remaining() end end out(r)") == ["500"], \
            "the lantern on the nearby rack must be reloaded from the rack"
    finally:
        game.close()


def test_tutorial_aim_keys_use_target_context(_g):
    with TemporaryDirectory(prefix="bn-e2e-tutorial-target-") as directory:
        userdir = Path(directory)
        write_user_bindings(userdir, [
            {"type": "keybinding", "id": "fire", "category": "DEFAULTMODE",
             "bindings": [{"input_method": "keyboard", "key": "z"}]},
            {"type": "keybinding", "id": "force_melee", "category": "DEFAULTMODE",
             "bindings": [{"input_method": "keyboard", "key": "y"}]},
            {"type": "keybinding", "id": "NEXT_TARGET", "category": "TARGET",
             "bindings": [{"input_method": "keyboard", "key": "k"}]},
            {"type": "keybinding", "id": "QUIT", "category": "TARGET",
             "bindings": [{"input_method": "keyboard", "key": "j"}]},
        ])
        game = Game(name="bn-e2e-tutorial-target", cols=174, rows=45,
                    userdir=userdir, owns_userdir=True, options=TUTORIAL_OPTIONS)
        try:
            initial_lessons(game, "modern")
            game.define_lua(HELPERS)
            empty_inventory(game)
            assert game.lua("M:clear_items_at(here(0,0)) out('ok')") == ["ok"]
            assert game.lua(
                "local a=gapi.get_avatar() "
                "local gun=a:create_item(ItypeId.new('model_10_revolver'),-1) "
                "a:create_item(ItypeId.new('38_special'),6) "
                "out(a:wield(gun))") == ["true"]
            game.keys("x", delay=0.25)
            close_any_lesson(game, "modern")
            game.keys("r", delay=0.5)
            game.wait_for("Reload item")
            game.keys("r", delay=0.5)
            deadline = time.time() + 60
            while time.time() < deadline and \
                    lesson_prefix("LESSON_GUN_FIRE", "modern") not in game.screen():
                game.keys("x", delay=0.25)
            screen = lesson(game, "LESSON_GUN_FIRE", "modern")
            popup = lesson_popup(screen, lesson_prefix("LESSON_GUN_FIRE", "modern"))
            assert re.search(r"\bz\b", popup), popup
            assert re.search(r"\by\b", popup), popup
            assert re.search(r"\bTab\b", popup), popup
            assert re.search(r"\bf\b", popup), popup
            assert re.search(r"\bk\b", popup), popup
            assert re.search(r"\bj\b", popup), popup
            assert not re.search(r"\bEsc\b", popup), \
                "the aiming cancel key must come from TARGET, not the global QUIT:\n" + popup
        finally:
            game.close()


def test_tutorial_look_names_rebound_selection_keys(_g):
    with TemporaryDirectory(prefix="bn-e2e-tutorial-look-") as directory:
        userdir = Path(directory)
        write_user_bindings(userdir, [{
            "type": "keybinding", "id": "shift_n", "category": "DEFAULTMODE",
            "bindings": [{"input_method": "keyboard", "key": "F"}],
        }])
        game = Game(name="bn-e2e-tutorial-look", cols=174, rows=45,
                    userdir=userdir, owns_userdir=True, options=TUTORIAL_OPTIONS)
        try:
            start_tutorial(game)
            if lesson_prefix("LESSON_INTRO", "modern") not in game.screen():
                game.keys("x", delay=0)
            lesson(game, "LESSON_INTRO", "modern")
            close_lesson(game, "LESSON_INTRO", "modern")
            lesson(game, "LESSON_MOVE", "modern")
            close_lesson(game, "LESSON_MOVE", "modern")
            game.keys("d", "d", delay=0.2)
            looking = lesson(game, "LESSON_LOOK", "modern")
            popup = lesson_popup(looking, lesson_prefix("LESSON_LOOK", "modern"))
            assert re.search(r"\bF\b", popup), \
                "a rebound tile-selection key must be named:\n" + popup
            assert "Shift + a movement key" not in popup, \
                "shifted movement is only the route while it is really bound:\n" + popup
        finally:
            game.close()


TESTS = [test_tutorial_lessons_supply_what_they_promise,
         test_modern_tutorial_routes_are_reachable,
         test_classic_tutorial_preserves_classic_controls,
         test_tutorial_move_names_replaced_binding,
         test_tutorial_names_action_key_rebound_during_play,
         test_tutorial_unbound_action_shows_reachable_route,
         test_tutorial_aim_keys_use_target_context,
         test_tutorial_look_names_rebound_selection_keys,
         test_tutorial_room_lessons_trigger,
         test_tutorial_dispenser_and_remote_reload]
