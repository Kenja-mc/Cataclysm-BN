import re
import time
from contextlib import contextmanager

from aim_reticle import action_clock
from contextual_hub import contextual_game
from fixtures import shared_game
from helpers import (HELPERS, arena, bub_pos, count_carried, empty_inventory, give, settle, spawn,
                     wait_until)
from map_mouse import mouse_view
from safe_click import see_everything


@contextmanager
def quiet_game(name):
    with contextual_game(name) as game:
        assert game.lua("for _,m in ipairs(gapi.get_all_monsters()) do m:set_hp(0) end out('ok')") == ["ok"]
        settle(game)
        yield game


def abs_x(game):
    return int(game.lua("out(gapi.get_avatar():abs_pos().x)")[0])


def far_door(game):
    assert game.lua("for dx=1,3 do M:set_ter_at(here(dx,0),TerId.new('t_floor'):int_id()) "
                    "M:set_furn_at(here(dx,0),FurnId.new('f_null'):int_id()) end "
                    "M:set_ter_at(here(4,0),TerId.new('t_door_c'):int_id()) out('ok')") == ["ok"]


def ter_at(game, dx):
    return game.lua(f"out(M:get_ter_at(here({dx},0)):str_id():str())")[0]


def click(game, dx, dy=0, button=0):
    x, y = game.find("@")
    game.click(x + dx, y + dy, button=button)


def door_distance(game):
    for line in game.screen().splitlines():
        x = line.find("@", 0, 95)
        if x < 0:
            continue
        door = line.find("+", x + 1)
        assert door > x, "the closed door must stay east of the avatar:\n" + game.screen()
        return door - x
    raise AssertionError("the avatar is not on the map:\n" + game.screen())


def screen_char(game, ch):
    for y, line in enumerate(game.screen().splitlines()):
        if ch in line[:95]:
            return line.index(ch), y
    return None


def test_second_click_goes_and_opens_a_far_door(_g):
    with quiet_game("bn-e2e-again-door") as game:
        far_door(game)
        start = abs_x(game)
        click(game, 4)
        assert "again: go and open the closed" in game.screen(), game.screen()
        assert abs_x(game) == start, "the first click only selects"
        click(game, 4)
        assert wait_until(lambda: abs_x(game) == start + 3), game.screen()
        assert wait_until(lambda: ter_at(game, 1) == "t_door_o"), game.screen()
        assert abs_x(game) == start + 3, "opening the door must not step into it"


def test_second_click_goes_and_picks_up(_g):
    with quiet_game("bn-e2e-again-pickup") as game:
        spawn(game, 3, 0, "rock")
        click(game, 3)
        assert count_carried(game, "rock") == 0
        click(game, 3)
        assert wait_until(lambda: count_carried(game, "rock") == 1), game.screen()


def test_clicking_two_different_tiles_never_walks(_g):
    with quiet_game("bn-e2e-again-two") as game:
        start = bub_pos(game)
        for dx, dy in ((3, 0), (0, 2), (3, 0), (-3, 0)):
            click(game, dx, dy)
            assert bub_pos(game) == start, "a click on another tile must only move the selection"


def test_second_click_takes_one_step_near_a_hostile(_g):
    with quiet_game("bn-e2e-again-hostile") as game:
        far_door(game)
        assert game.lua("local m=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(-4,3)) "
                        "m:set_moves(-100000) out(m ~= nil)") == ["true"]
        start = abs_x(game)
        assert door_distance(game) == 4
        click(game, 4)
        assert "again: one step (hostile in view)" in game.screen(), game.screen()
        click(game, 4)
        assert wait_until(lambda: door_distance(game) == 3), game.screen()
        game.settle_screen()
        assert door_distance(game) == 3, "a hostile in view must stop the walk after one step"
        click(game, 3)
        assert wait_until(lambda: door_distance(game) == 2), game.screen()
        click(game, 2)
        assert wait_until(lambda: door_distance(game) == 1), game.screen()
        assert abs_x(game) == start + 3
        assert ter_at(game, 1) == "t_door_c", "each further click takes one more step"


def test_escape_or_another_tile_cancels_the_next_step(_g):
    with quiet_game("bn-e2e-again-cancel") as game:
        far_door(game)
        assert game.lua("local m=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(-4,3)) "
                        "m:set_moves(-100000) out(m ~= nil)") == ["true"]
        start = abs_x(game)
        assert door_distance(game) == 4
        click(game, 4)
        click(game, 4)
        assert wait_until(lambda: door_distance(game) == 3), game.screen()
        game.settle_screen()
        click(game, 0, 2)
        assert door_distance(game) == 3, "selecting another tile must not walk"
        click(game, 3)
        assert door_distance(game) == 3, \
            "one click on the old goal after another tile must only select"
        click(game, 3)
        assert wait_until(lambda: door_distance(game) == 2), game.screen()
        game.settle_screen()
        game.keys("Escape", delay=0.6)
        game.wait_for("MAIN MENU")
        game.keys("Escape", delay=0.6)
        game.wait_gone("MAIN MENU")
        click(game, 2)
        assert door_distance(game) == 2, "one click on the old goal after Escape must only select"
        assert abs_x(game) == start + 2
        assert ter_at(game, 2) == "t_door_c"


def test_f_after_a_hostile_step_attacks_the_adjacent_enemy(_g):
    with quiet_game("bn-e2e-again-hostile-f") as game:
        assert game.lua("local m=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(1,1)) "
                        "m:set_moves(-100000) out(m ~= nil)") == ["true"]
        start = abs_x(game)
        click(game, 4)
        click(game, 4)
        assert wait_until(lambda: abs_x(game) == start + 1), game.screen()
        game.settle_screen()
        clock = action_clock(game)
        game.keys("f", delay=1)
        assert action_clock(game) > clock, "f must attack the adjacent zombie:\n" + game.screen()
        assert "nothing there to attack" not in game.screen().lower(), game.screen()


def test_hover_stays_live_after_selecting_ground(_g):
    with quiet_game("bn-e2e-again-hover") as game:
        far_door(game)
        click(game, 0, 2)
        x, y = game.find("@")
        game.hover(x + 4, y)
        assert "closed wood door" in mouse_view(game), "selecting ground must not freeze hovering"


def test_right_click_unlocks_a_locked_enemy(_g):
    with quiet_game("bn-e2e-again-unlock") as game:
        assert game.lua("local m=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(2,0)) "
                        "m:set_moves(-100000) out(m ~= nil)") == ["true"]
        x, y = game.find("@")
        game.hover(x + 2, y)
        assert "out of reach; right: lock" in game.screen(), \
            "fists cannot hit two tiles away, so the hint must not promise an attack:\n" + game.screen()
        click(game, 2, button=2)
        game.hover(x, y + 3)
        assert "zombie" in mouse_view(game), "a locked enemy keeps the inspector"
        click(game, 2, button=2)
        game.hover(x, y + 3)
        assert "zombie" not in mouse_view(game), "the second right click must release the lock"


def test_right_click_menu_walks_over(_g):
    with quiet_game("bn-e2e-again-menu") as game:
        start = abs_x(game)
        click(game, 3, button=2)
        game.wait_for("walk here")
        x, _ = game.find("@")
        row = next(line for line in game.screen().splitlines() if "h walk here" in line)
        assert row.index("walk here") > x + 3, "the menu must open beside the clicked tile:\n" + game.screen()
        game.keys("h", delay=0.8)
        assert wait_until(lambda: abs_x(game) == start + 3), game.screen()


def test_a_blocked_tile_says_so(_g):
    with quiet_game("bn-e2e-again-blocked") as game:
        assert game.lua("for dx=2,4 do for dy=-1,1 do if not (dx==3 and dy==0) then "
                        "M:set_ter_at(here(dx,dy),TerId.new('t_window_no_curtains'):int_id()) end end end "
                        "out('ok')") == ["ok"]
        start = bub_pos(game)
        click(game, 3)
        assert "no way there" in game.screen(), game.screen()
        click(game, 3)
        assert bub_pos(game) == start


def test_walking_goes_around_visible_fire(_g):
    with quiet_game("bn-e2e-again-fire") as game:
        assert game.lua("M:add_field_at(here(2,0),FieldTypeId.new('fd_fire'):int_id(),1,"
                        "TimeDuration.from_turns(500)) out('ok')") == ["ok"]
        settle(game)
        start = abs_x(game)
        click(game, 4)
        assert "again: walk here" in game.screen(), game.screen()
        click(game, 4)
        assert wait_until(lambda: "Really step into" in game.screen() or "Auto-move canceled" in game.screen()
                          or "again:" not in game.screen(), 10), game.screen()
        game.settle_screen()
        assert "Really step into" not in game.screen(), \
            "open floor surrounds the fire, so the walk must not lead into it:\n" + game.screen()
        assert wait_until(lambda: abs_x(game) == start + 4), game.screen()


def test_fire_filling_the_only_way_still_asks(_g):
    with quiet_game("bn-e2e-again-corridor") as game:
        assert game.lua("for dx=1,3 do for _,dy in ipairs({-1,1}) do "
                        "M:set_ter_at(here(dx,dy),TerId.new('t_rock'):int_id()) end end "
                        "for dy=-13,13 do if dy~=0 then M:set_ter_at(here(2,dy),TerId.new('t_rock'):int_id()) end end "
                        "M:add_field_at(here(2,0),FieldTypeId.new('fd_fire'):int_id(),1,"
                        "TimeDuration.from_turns(500)) out('ok')") == ["ok"]
        settle(game)
        start = abs_x(game)
        click(game, 3)
        click(game, 3)
        game.wait_for("Really step into")
        game.keys("Escape", delay=0.6)
        assert abs_x(game) == start + 1, "declining must stop beside the fire"


def test_swap_character_forgets_the_click_again_goal(_g):
    with contextual_game("bn-e2e-246-control", PROMPT_ON_CHARACTER_DEATH="false",
                         DEATHCAM="never", YN_HOTKEYS="true") as game:
        pos = game.lua(
            "game.add_hook('on_control_npc', function() "
            "local p=gapi.get_avatar():abs_pos() "
            "gapi.add_msg(string.format('SWAPABS %d,%d', p.x, p.y)) end) "
            "for _,m in ipairs(gapi.get_all_monsters()) do m:set_hp(0) end "
            "local a=gapi.get_avatar() local pa=a:abs_pos() "
            "local N=M:place_npc(here(0,-1),'farmer') N.name='Pal' "
            "N:set_attitude(NpcAttitude.NPCATT_WAIT) "
            "N:set_faction_id(FactionId.new('your_followers')) N:clear_bionics() "
            "gapi.add_npc_follower(N) "
            "a:set_all_parts_hp_cur(1) "
            "local z=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(2,1)) "
            "z:set_moves(1000) out(pa.x, pa.y)")[0].split(",")
        x0, y0 = (int(v) for v in pos)
        a = game.find("@")
        game.click(a[0] + 3, a[1])
        game.click(a[0] + 3, a[1])
        deadline = time.time() + 60
        answered = False
        while time.time() < deadline:
            screen = game.screen()
            if "Continue as one of your followers?" in screen:
                break
            if "Your character is dead" in screen and not answered:
                game.keys("y", delay=0.8)
                answered = True
                time.sleep(0.8)
            else:
                time.sleep(0.2)
        assert "Continue as one of your followers?" in game.screen(), game.screen()
        game.keys("1", delay=1.5)
        if not wait_until(lambda: "Continue as one of your followers?" not in game.screen(), timeout=5):
            game.keys("Enter", delay=1.5)
        game.settle_screen()
        match = re.search(r"SWAPABS (-?\d+),(-?\d+)", game.screen())
        assert match, "the control hook must report the new avatar position:\n" + game.screen()
        nx, ny = int(match.group(1)), int(match.group(2))
        a = game.find("@")
        assert a is not None, "the controlled follower must be on the map:\n" + game.screen()
        px, py = a[0] + x0 + 3 - nx, a[1] + y0 - ny
        game.hover(px, py)
        hovered = game.screen()
        game.click(px, py)
        game.settle_screen()
        time.sleep(0.3)
        new_pos = [int(v) for v in game.lua(
            "local p=gapi.get_avatar():abs_pos() out(p.x,p.y)")[0].split(",")]
        assert new_pos == [nx, ny], \
            f"one click on the old goal moved the new character from {[nx, ny]} to {new_pos}:\n" + hovered
        assert "again:" not in hovered, \
            "the old goal must not be offered after the character swap:\n" + hovered


def test_locking_a_hostile_on_the_remembered_goal_offers_unlock(_g):
    with quiet_game("bn-e2e-246-hint") as game:
        assert game.lua(
            "for _,d in ipairs({{5,-1},{5,0},{5,1},{4,1},{4,-1},{3,1},{3,-1}}) do "
            "M:set_ter_at(here(d[1],d[2]),TerId.new('t_rock'):int_id()) end "
            "local m=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(4,0)) "
            "m:set_moves(-50) out(m ~= nil)") == ["true"]
        a = game.find("@")
        game.click(a[0] + 3, a[1])
        game.click(a[0] + 3, a[1])
        assert wait_until(lambda: screen_char(game, "Z") ==
                          (game.find("@")[0] + 2, game.find("@")[1])), \
            "the zombie must move onto the remembered goal:\n" + game.screen()
        z = screen_char(game, "Z")
        game.hover(z[0], z[1])
        assert "right: lock" in game.screen(), game.screen()
        game.click(z[0], z[1], button=2)
        assert "right: unlock" in game.screen(), \
            "after locking the hostile the hint must offer to unlock:\n" + game.screen()
        assert "zombie" in mouse_view(game)
        game.click(z[0], z[1], button=2)
        assert "Mouse View" not in game.screen(), \
            "the second right click must unlock and close the inspector:\n" + game.screen()


HOTBAR_OPTIONS = {
    "CONTROL_SCHEME": "modern", "SAFEMODE": "false", "SHOW_WELCOME": "false",
    "SHOW_TIPS": "false", "ANIMATIONS": "false", "INITIAL_TIME": "12",
}


def hotbar_setup(game):
    empty_inventory(game)
    arena(game)
    see_everything(game, True)
    settle(game)


def test_hotbar_click_forgets_the_click_again_goal(_g):
    with shared_game("bn-e2e-246-hotbar", options=HOTBAR_OPTIONS, layout="fusion",
                     cols=160, rows=45, define=HELPERS, setup=hotbar_setup) as game:
        assert game.lua("for _,m in ipairs(gapi.get_all_monsters()) do m:set_hp(0) end "
                        "local a=gapi.get_avatar() a:clear_effects() out('ok')") == ["ok"]
        far_door(game)
        give(game, "hat_hard", 1)
        assert game.lua("gapi.get_avatar():set_value('hotbar_2','hat_hard') out('ok')") == ["ok"]
        assert game.lua("local m=gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(-4,3)) "
                        "m:set_moves(-100000) out(m ~= nil)") == ["true"]
        game.settle_screen()
        a = game.find("@")
        assert door_distance(game) == 4, game.screen()
        game.click(a[0] + 4, a[1])
        assert "again: one step (hostile in view)" in game.screen(), game.screen()
        game.click(a[0] + 4, a[1])
        assert wait_until(lambda: door_distance(game) == 3), game.screen()
        game.settle_screen()
        hit = next(((line.index("hard"), y) for y, line in enumerate(game.screen().splitlines())
                    if "hard" in line), None)
        assert hit is not None, "hotbar item not on screen:\n" + game.screen()
        game.click(hit[0] + 1, hit[1])
        game.settle_screen()
        a = game.find("@")
        game.hover(a[0] + 3, a[1])
        before_click = game.screen()
        game.click(a[0] + 3, a[1])
        game.settle_screen()
        assert door_distance(game) == 3, \
            "one click on the old goal after using the hotbar must only select:\n" + before_click
        assert game.lua("local n='' for _,w in ipairs(gapi.get_avatar():wielded_items()) do "
                        "n=n..w:get_type():str() end out(n)") == ["hat_hard"], \
            "the hotbar click must use the hard hat:\n" + game.screen()


def test_bare_floor_beside_you_has_one_hint(_g):
    with quiet_game("bn-e2e-again-floor") as game:
        x, y = game.find("@")
        game.hover(x + 1, y)
        assert "click: select" in game.screen(), game.screen()
        click(game, 1)
        assert "again: step here" in game.screen(), game.screen()


TESTS = [test_second_click_goes_and_opens_a_far_door, test_second_click_goes_and_picks_up,
         test_clicking_two_different_tiles_never_walks, test_second_click_takes_one_step_near_a_hostile,
         test_f_after_a_hostile_step_attacks_the_adjacent_enemy,
         test_escape_or_another_tile_cancels_the_next_step,
         test_hover_stays_live_after_selecting_ground, test_right_click_unlocks_a_locked_enemy,
         test_right_click_menu_walks_over, test_a_blocked_tile_says_so,
         test_walking_goes_around_visible_fire, test_fire_filling_the_only_way_still_asks,
         test_swap_character_forgets_the_click_again_goal,
         test_locking_a_hostile_on_the_remembered_goal_offers_unlock,
         test_hotbar_click_forgets_the_click_again_goal,
         test_bare_floor_beside_you_has_one_hint]
