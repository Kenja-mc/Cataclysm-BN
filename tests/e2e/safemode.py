import re

from helpers import (HELPERS, arena, bub_pos, empty_inventory, exploration_arena, settle,
                     start_new_game, wait_until)
from tmux_game import Game


def test_smart_safe_mode(g):
    smart = Game(name="bn-e2e-smart-safe", options={"SAFEMODE": "true"})
    try:
        start_new_game(smart)
        smart.define_lua(HELPERS)
        exploration_arena(smart)
        assert smart.lua("for _,cr in ipairs(gapi.get_all_monsters()) do "
                         "cr:make_friendly() end out('ok')") == ["ok"]
        smart.lua("for dx=-1,1 do for dy=-1,1 do if dx ~= 0 or dy ~= 0 then "
                  "M:set_ter_at(here(6+dx,dy), TerId.new('t_reinforced_glass'):int_id()) end end end "
                  "M:set_ter_at(here(6,0), TerId.new('t_floor'):int_id()) "
                  "gapi.place_monster_at(MonsterTypeId.new('mon_zombie'), here(6,0)) out('ok')")
        settle(smart)
        smart.keys("x", delay=0.6)
        start = bub_pos(smart)
        smart.keys("n", delay=0.6)
        assert wait_until(lambda: bub_pos(smart) != start, timeout=60), \
            "auto-explore should run with a zombie locked in a glass cell:\n" + smart.screen()
        smart.keys("Escape", delay=0.3)
        arena(smart)
        smart.lua("gapi.place_monster_at(MonsterTypeId.new('mon_zombie'), here(3,0)) out('ok')")
        smart.keys("x", delay=0.6)
        smart.keys("n", delay=0.6)
        assert wait_until(lambda: "enemies in sight" in smart.screen(), timeout=30), \
            "a zombie that can reach you should stop auto-explore:\n" + smart.screen()
    finally:
        smart.close()


def go_underground(game):
    assert game.lua(
        "local a=gapi.get_avatar() local p=a:get_pos_ms() "
        "a:clear_bionics() a:clear_mutations() a:clear_morale() a:drop_all_items() "
        "a:set_pos_ms(TripointBubMs.new(p.x,p.y,p.z-1)) "
        "a:set_mutation(MutationBranchId.new('DEBUG_NIGHTVISION')) "
        "for _,cr in ipairs(gapi.get_all_monsters()) do cr:set_hp(0) end out('ok')"
    ) == ["ok"]


def test_smart_safe_mode_horde(g):
    smart = Game(name="bn-e2e-smart-horde",
                 options={"SAFEMODE": "false", "SMART_SAFEMODE": "true"})
    try:
        start_new_game(smart)
        smart.define_lua(HELPERS)
        go_underground(smart)
        arena(smart)
        assert smart.lua(
            "for dx=-12,12 do for dy=-12,12 do local p=here(dx,dy) "
            "M:set_ter_at(p, TerId.new('t_floor'):int_id()) "
            "M:set_furn_at(p, FurnId.new('f_null'):int_id()) end end "
            "for dx=-2,2 do for dy=-2,2 do if math.max(math.abs(dx),math.abs(dy))==2 then "
            "M:set_ter_at(here(dx,dy), TerId.new('t_reinforced_glass'):int_id()) end end end "
            "for dx=-6,4,2 do for _,dy in ipairs({-6,6}) do "
            "local mon=assert(gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(dx,dy)),"
            "'blocked horde spawn') mon:set_moves(-1000000) end end out('ok')"
        ) == ["ok"]
        settle(smart)
        assert smart.lua("out(#gapi.get_avatar():get_hostile_creatures(20))") == ["12"]
        smart.keys("n", delay=0.6)
        smart.wait_for("Nothing left to explore nearby", timeout=30)
        assert "enemies in sight" not in smart.screen(), \
            "all twelve blocked routes should be checked:\n" + smart.screen()
        assert smart.lua(
            "local mon=assert(gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(6,6)),"
            "'blocked thirteenth spawn') mon:set_moves(-1000000) out('ok')"
        ) == ["ok"]
        settle(smart)
        assert smart.lua("out(#gapi.get_avatar():get_hostile_creatures(20))") == ["13"]
        smart.keys("n", delay=0.6)
        smart.wait_for("enemies in sight", timeout=30)
        assert "enemies in sight" in smart.screen(), \
            "the unchecked thirteenth hostile must block auto-explore:\n" + smart.screen()
    finally:
        smart.close()


def game_turn(game):
    return int(game.lua("out(gapi.current_turn():to_turn())")[0])


def wait_an_hour(game):
    game.keys("C-x", delay=0.8)
    game.wait_for("1 hour", timeout=20)
    row = next(line for line in game.screen().splitlines() if "1 hour" in line)
    hotkey = re.search(r"(\S)\s+(?:Wait )?(?:for )?1 hour", row)
    assert hotkey, f"the wait menu should offer a hotkey for one hour:\n{game.screen()}"
    game.keys(hotkey.group(1), delay=0.3)


def wait_has_ended(screen):
    finished = "You finish waiting" in screen and "waiting…" not in screen
    return finished or "Stop waiting?" in screen


def hears_walkers_through_a_quiet_hour(game):
    start = game_turn(game)
    assert game.lua(
        "M:add_field_at(here(12,0),FieldTypeId.new('fd_fire'):int_id(),3,TimeDuration.from_turns(0)) "
        "for _,mon in ipairs(WALKERS) do mon:set_moves(1000) end out('ok')"
    ) == ["ok"]
    wait_an_hour(game)
    game.settle_screen(minimum=1.5)
    assert wait_until(lambda: wait_has_ended(game.screen()), timeout=240), game.screen()
    assert "Stop waiting?" not in game.screen(), \
        "zombies with no route in should not interrupt waiting:\n" + game.screen()
    assert game_turn(game) - start >= 3600, game.screen()
    return game.lua(
        "local heard=false for _,m in ipairs(gapi.get_messages(100)) do "
        "heard=heard or m.text:find('^From .+ you hear ')~=nil end out(heard)"
    ) == ["true"]


def test_footsteps_behind_walls_do_not_interrupt_waiting(g):
    smart = Game(name="bn-e2e-smart-noise",
                 options={"SAFEMODE": "false", "SMART_SAFEMODE": "true", "STATIC_NPC": "false",
                          "STARTING_NPC": "never", "RANDOM_NPC": "false", "SPAWN_DENSITY": "0",
                          "SPAWN_ANIMAL_DENSITY": "0", "WANDER_SPAWNS": "false", "VEHICLE_SPAWNRATE": "0"})
    try:
        start_new_game(smart)
        smart.define_lua(HELPERS)
        empty_inventory(smart)
        arena(smart)
        assert smart.lua(
            "for dx=-12,12 do for dy=-12,12 do local p=here(dx,dy) "
            "M:set_ter_at(p, TerId.new(math.max(math.abs(dx),math.abs(dy))==2 "
            "and 't_fault' or 't_floor'):int_id()) "
            "M:set_furn_at(p, FurnId.new('f_null'):int_id()) "
            "local cr=gapi.get_creature_at(p) if cr and not cr:is_avatar() then park(cr) end end end out('ok')"
        ) == ["ok"]
        assert smart.lua("for _,cr in ipairs(gapi.get_all_monsters()) do cr:set_hp(0) end out('ok')") == ["ok"]
        settle(smart)
        assert smart.lua(
            "for _,cr in ipairs(gapi.get_all_monsters()) do cr:set_moves(-1000000000) end WALKERS={} "
            "for dx=-10,10,5 do for _,dy in ipairs({-11,11}) do "
            "local cr=gapi.get_creature_at(here(dx,dy)) if cr then park(cr) end "
            "table.insert(WALKERS,assert(gapi.place_monster_at(MonsterTypeId.new('mon_zombie_nemesis'),here(dx,dy)))) "
            "end end out('ok')"
        ) == ["ok"]
        assert any(hears_walkers_through_a_quiet_hour(smart) for _ in range(6)), \
            "the zombies must be heard for this to prove anything:\n" + smart.screen()

        assert smart.lua(
            "M:set_ter_at(here(2,0), TerId.new('t_floor'):int_id()) "
            "local cr=gapi.get_creature_at(here(3,0)) if cr then park(cr) end "
            "assert(gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(3,0))) out('ok')"
        ) == ["ok"]
        wait_an_hour(smart)
        smart.wait_for("Stop waiting?", timeout=60)
    finally:
        smart.close()


TESTS = [
    test_smart_safe_mode,
    test_smart_safe_mode_horde,
    test_footsteps_behind_walls_do_not_interrupt_waiting,
]
