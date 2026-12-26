import json
import tempfile
from pathlib import Path

from helpers import HELPERS, arena, bub_pos, exploration_arena, settle, start_new_game, wait_until
from tmux_game import Game


def test_auto_explore(g):
    exploration_arena(g)
    assert g.lua("for _,m in ipairs(gapi.get_all_monsters()) do m:set_hp(0) end "
                 "for _,n in ipairs(gapi.get_all_npcs()) do park(n) end out('ok')") == ["ok"]
    start = bub_pos(g)
    g.keys("n", delay=0.6)
    assert wait_until(lambda: bub_pos(g) != start, timeout=15), "n should start walking:\n" + g.screen()
    assert "Auto-move canceled" not in g.screen(), g.screen()


def test_auto_explore_points_at_the_closed_door(g):
    arena(g)
    assert g.lua("for _,m in ipairs(gapi.get_all_monsters()) do park(m) end "
                 "for dx=-2,2 do for dy=-2,2 do if math.max(math.abs(dx),math.abs(dy))==2 then "
                 "M:set_ter_at(here(dx,dy), TerId.new('t_wall'):int_id()) end end end "
                 "M:set_ter_at(here(2,0), TerId.new('t_door_c'):int_id()) out('ok')") == ["ok"]
    settle(g)
    start = bub_pos(g)
    g.keys("n", delay=0.8)
    assert newest_message_has(g, "closed door to the east"), g.screen()
    assert bub_pos(g) == start, "auto-explore must not open or walk through the door:\n" + g.screen()

    assert g.lua("M:set_ter_at(here(2,0), TerId.new('t_wall'):int_id()) out('ok')") == ["ok"]
    settle(g)
    g.keys("n", delay=0.8)
    assert newest_message_has(g, "Nothing left to explore nearby."), g.screen()


def test_auto_explore_skips_a_spot_someone_stands_on(g):
    arena(g)
    assert g.lua("for _,m in ipairs(gapi.get_all_monsters()) do park(m) end "
                 "for _,n in ipairs(gapi.get_all_npcs()) do park(n) end "
                 "for dx=-4,2 do for dy=-2,2 do if dx==-4 or dx==2 or math.abs(dy)==2 then "
                 "M:set_ter_at(here(dx,dy), TerId.new('t_wall'):int_id()) end end end "
                 "M:set_ter_at(here(2,0), TerId.new('t_floor'):int_id()) "
                 "M:set_ter_at(here(-4,0), TerId.new('t_floor'):int_id()) "
                 "BYSTANDER=M:place_npc(here(2,0),'farmer') "
                 "BYSTANDER:set_attitude(NpcAttitude.NPCATT_NULL) out('ok')") == ["ok"]
    settle(g)
    start = bub_pos(g)
    try:
        g.keys("n", delay=0.8)
        assert wait_until(lambda: bub_pos(g)[0] < start[0], timeout=10), (
            "auto-explore must take the free opening, not walk into the person in the near one:\n" + g.screen())
        assert not newest_message_has(g, "Move into the NPC"), g.screen()
    finally:
        g.lua("park(BYSTANDER) out('ok')")


def newest_message_has(g, text):
    return g.lua(f"local t=gapi.get_messages(1) out(t[#t].text:find('{text}',1,true)~=nil)") == ["true"]


def test_wasd_movement(g):
    arena(g)
    steps = {"d": (1, 0), "a": (-1, 0), "s": (0, 1), "w": (0, -1),
             "e": (1, -1), "z": (-1, 1), "c": (1, 1), "q": (-1, -1)}
    for key, (dx, dy) in steps.items():
        before = bub_pos(g)
        g.keys(key, delay=0.8)
        after = bub_pos(g)
        assert after == (before[0] + dx, before[1] + dy, before[2]), f"{key}: {before} -> {after}"


def test_wait_keeps_position(g):
    before = bub_pos(g)
    g.keys("x", delay=0.8)
    assert bub_pos(g) == before


def test_blocked_step_says_why(g):
    arena(g)
    assert g.lua("M:set_ter_at(here(1,0), TerId.new('t_wall'):int_id()) out('ok')") == ["ok"]
    before = bub_pos(g)
    g.keys("d", delay=0.8)
    assert bub_pos(g) == before
    assert "is in the way" in g.screen(), g.screen()


def test_classic_control_scheme(g):
    classic = Game(name="bn-e2e-classic", options={"SAFEMODE": "false", "CONTROL_SCHEME": "classic"})
    try:
        start_new_game(classic)
        classic.keys(".", delay=0.6)
        classic.define_lua(HELPERS)
        arena(classic)
        for key, (dx, dy) in {"l": (1, 0), "k": (0, -1), "h": (-1, 0), "j": (0, 1)}.items():
            before = bub_pos(classic)
            classic.keys(key, delay=0.8)
            assert bub_pos(classic) == (before[0] + dx, before[1] + dy, before[2]), key
        assert "wasd move" not in classic.screen()
        assert classic.lua("gapi.place_monster_at(MonsterTypeId.new('mon_zombie'), here(1,0)) out('ok')") == ["ok"]
        before = zombie_hp(classic)
        for _ in range(20):
            classic.keys("l", delay=1)
            if zombie_hp(classic) != before:
                break
        assert zombie_hp(classic) != before, "walking into a zombie attacks it in classic"
    finally:
        classic.close()


def test_old_full_keybindings_file(g):
    import json, tempfile
    dump = [{"id": e["id"], "category": e.get("category", "default"), "bindings": e["bindings"]}
            for e in json.load(open("data/raw/keybindings/keybindings.json")) if "bindings" in e]
    path = Path(tempfile.mkdtemp()) / "keybindings.json"
    path.write_text(json.dumps(dump))
    old = Game(name="bn-e2e-oldkeys", options={"SAFEMODE": "false"}, keybindings=str(path))
    try:
        start_new_game(old)
        old.define_lua(HELPERS)
        settle(old)
        arena(old)
        for key, (dx, dy) in {"d": (1, 0), "w": (0, -1), "e": (1, -1)}.items():
            before = bub_pos(old)
            old.keys(key, delay=0.8)
            assert bub_pos(old) == (before[0] + dx, before[1] + dy, before[2]), key
        assert "wasd move" in old.screen()
    finally:
        old.close()


def zombie_hp(g):
    out = g.lua("local m=gapi.get_monster_at(here(1,0)) if m then out(m:get_hp()) else out(-1) end")
    return int(out[0])


TESTS = [
    test_auto_explore,
    test_auto_explore_points_at_the_closed_door,
    test_auto_explore_skips_a_spot_someone_stands_on,
    test_wasd_movement,
    test_wait_keeps_position,
    test_blocked_step_says_why,
    test_classic_control_scheme,
    test_old_full_keybindings_file,
]
