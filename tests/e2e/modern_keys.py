from aim_reticle import action_clock
from contextual_hub import contextual_game
from helpers import bub_pos, settle, spawn, wait_until
from vehicle_box import spawn_vehicle, take_control, vehicle_game

SCREENS = (
    ("b", "NESTED"),
    ("&", "NESTED"),
    ("*", "Constructions"),
    ("k", "ENCUMBRANCE AND WARMTH"),
    ("@", "ENCUMBRANCE AND WARMTH"),
    ("l", "rock"),
    ("N", "Are you sure you want to sleep?"),
    ("$", "Are you sure you want to sleep?"),
    ("u", "You have nothing to drop."),
    ("(", "You don't have any items you could disassemble."),
    ("%", "You don't have any items with registered uses!"),
    ("_", "Keep hands free"),
    (")", "ACHIEVEMENTS"),
    ('"', "Change to which movement mode?"),
    ("|", "Wait till daylight"),
    (",", "Pick up"),
)


def quiet_modern(name, **options):
    return contextual_game(name, SHOW_TIPS="false", SHOW_WELCOME="false", **options)


def test_modern_screen_keys_open_their_screens(_game):
    with quiet_modern("bn-e2e-modern-keys") as game:
        spawn(game, 1, 0, "rock", 2)
        failures = []
        for key, expected in SCREENS:
            assert expected not in game.screen(), f"{expected} is already shown before {key}"
            before = action_clock(game)
            game.keys(key, delay=0.2)
            if not wait_until(lambda: expected in game.screen(), timeout=10):
                failures.append(f"{key} did not show {expected}:\n{game.screen()}")
            game.keys("Escape", delay=0.4)
            if expected in game.screen():
                game.keys("Escape", delay=0.4)
            if action_clock(game) != before:
                failures.append(f"opening and leaving {key} spent time")
        assert not failures, "\n".join(failures)


def test_modern_period_waits_a_turn(_game):
    with quiet_modern("bn-e2e-modern-period") as game:
        place, clock = bub_pos(game), action_clock(game)
        game.keys(".", delay=0.3)
        assert wait_until(lambda: action_clock(game) > clock, timeout=10), game.screen()
        assert bub_pos(game) == place, "waiting must not move the player"


def test_modern_o_closes_the_only_door(_game):
    with quiet_modern("bn-e2e-modern-close", AUTOSELECT_SINGLE_VALID_TARGET="true") as game:
        assert game.lua("M:set_ter_at(here(1,0),TerId.new('t_door_o'):int_id()) out('ok')") == ["ok"]
        settle(game)
        game.keys("o", delay=0.4)
        assert wait_until(lambda: game.lua("out(M:get_ter_at(here(1,0)):str_id():str())") == ["t_door_c"],
                          timeout=10), game.screen()


def test_modern_j_jumps_an_obstacle(_game):
    with quiet_modern("bn-e2e-modern-jump", AUTOSELECT_SINGLE_VALID_TARGET="true") as game:
        assert game.lua("M:set_furn_at(here(1,0),FurnId.new('f_sandbag_half'):int_id()) out('ok')") == ["ok"]
        x, y, z = bub_pos(game)
        game.keys("j", delay=0.6)
        if "Jump across where?" in game.screen():
            game.keys("d", delay=0.6)
        assert wait_until(lambda: bub_pos(game) == (x + 2, y, z), timeout=10), game.screen()


def test_modern_shift_r_toggles_running(_game):
    with quiet_modern("bn-e2e-modern-run") as game:
        running = "out(gapi.get_avatar():get_movement_mode()==CharacterMoveMode.run)"
        assert game.lua("gapi.get_avatar():set_movement_mode(CharacterMoveMode.walk) out('ok')") == ["ok"]
        game.keys("R", delay=0.4)
        assert wait_until(lambda: game.lua(running) == ["true"], timeout=10), game.screen()
        game.keys("R", delay=0.4)
        assert wait_until(lambda: game.lua(running) == ["false"], timeout=10), game.screen()


def test_modern_f5_quicksaves(_game):
    with quiet_modern("bn-e2e-modern-quicksave") as game:
        def newest_save():
            return max((path.stat().st_mtime_ns for path in game.userdir.glob("save/*/*.sav*")), default=0)

        settle(game)
        before = newest_save()
        game.keys("F5", delay=0.5)
        assert wait_until(lambda: newest_save() > before, timeout=60), game.screen()


def test_modern_shift_v_reaches_vehicle_controls(_game):
    game = vehicle_game("bn-e2e-modern-drive", CONTROL_SCHEME="modern")
    try:
        spawn_vehicle(game)
        take_control(game)
        game.keys("V", delay=0.5)
        game.wait_for("Vehicle controls", timeout=15)
        assert "Stop driving" in game.screen(), game.screen()
        game.keys("Escape", delay=0.5)
    finally:
        game.close()


TESTS = [test_modern_screen_keys_open_their_screens,
         test_modern_period_waits_a_turn,
         test_modern_o_closes_the_only_door,
         test_modern_j_jumps_an_obstacle,
         test_modern_shift_r_toggles_running,
         test_modern_f5_quicksaves,
         test_modern_shift_v_reaches_vehicle_controls]
