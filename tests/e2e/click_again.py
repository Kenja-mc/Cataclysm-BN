from contextlib import contextmanager

from contextual_hub import contextual_game
from helpers import bub_pos, count_carried, settle, spawn, wait_until
from map_mouse import mouse_view


@contextmanager
def quiet_game(name):
    with contextual_game(name) as game:
        assert game.lua("for _,m in ipairs(gapi.get_all_monsters()) do m:set_hp(0) end out('ok')") == ["ok"]
        settle(game)
        yield game


def abs_x(game):
    return int(game.lua("out(gapi.get_avatar():abs_pos().x)")[0])


def far_door(game):
    assert game.lua("M:set_ter_at(here(4,0),TerId.new('t_door_c'):int_id()) out('ok')") == ["ok"]


def ter_at(game, dx):
    return game.lua(f"out(M:get_ter_at(here({dx},0)):str_id():str())")[0]


def click(game, dx, dy=0, button=0):
    x, y = game.find("@")
    game.click(x + dx, y + dy, button=button)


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
        click(game, 4)
        assert "again: one step (hostile in view)" in game.screen(), game.screen()
        click(game, 4)
        assert wait_until(lambda: abs_x(game) == start + 1), game.screen()
        game.settle_screen()
        assert abs_x(game) == start + 1, "a hostile in view must stop the walk after one step"
        assert ter_at(game, 3) == "t_door_c"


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


TESTS = [test_second_click_goes_and_opens_a_far_door, test_second_click_goes_and_picks_up,
         test_clicking_two_different_tiles_never_walks, test_second_click_takes_one_step_near_a_hostile,
         test_hover_stays_live_after_selecting_ground, test_right_click_unlocks_a_locked_enemy,
         test_right_click_menu_walks_over, test_a_blocked_tile_says_so]
