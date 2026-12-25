import re

from agent_actions import menu_rows
from contextual_hub import contextual_game
from helpers import action_menu, give, settle, wait_until
from menu_scrollbars import open_main_menu
from tmux_game import Game, start_new_game

EDITOR = "Type to find a command"


def key_row(game, label):
    row = next((line for line in game.screen().splitlines() if f"{label}:" in line), "")
    return row.split(f"{label}:", 1)[1].strip(" │") if row else ""


def open_editor(game):
    game.keys("?", delay=0.5)
    game.wait_for(EDITOR)


def discard_changes(game):
    game.keys("Escape", delay=0.4)
    game.wait_for("Save changes?")
    game.keys("Escape", delay=0.6)
    game.wait_gone(EDITOR)


def test_enter_adds_a_key_and_delete_clears_it(_g):
    with contextual_game("bn-e2e-custom-keys") as game:
        open_editor(game)
        game.type("smash nearby", delay=0.1)
        assert wait_until(lambda: key_row(game, "Smash Nearby Terrain") == "not set"), game.screen()
        game.keys("Enter", delay=0.4)
        game.wait_for("New key for Smash Nearby Terrain")
        game.keys("F7", delay=0.4)
        assert wait_until(lambda: key_row(game, "Smash Nearby Terrain") == "F7"), game.screen()
        game.keys("DC", delay=0.4)
        game.wait_for("Clear keys for Smash Nearby Terrain")
        game.keys("Left", "Enter", delay=0.4)
        assert wait_until(lambda: key_row(game, "Smash Nearby Terrain") == "not set"), game.screen()
        discard_changes(game)


def test_adding_a_key_keeps_the_existing_ones(_g):
    with contextual_game("bn-e2e-custom-keep") as game:
        open_editor(game)
        game.type("move north", delay=0.1)
        assert wait_until(lambda: key_row(game, "Move North") == "w, Up or Numpad 8"), game.screen()
        game.keys("Enter", delay=0.4)
        game.wait_for("New key for Move North")
        game.keys("F7", delay=0.4)
        assert wait_until(lambda: "F7" in key_row(game, "Move North")), game.screen()
        for key in ("w", "Up", "Numpad 8"):
            assert key in key_row(game, "Move North"), "a new key must not replace the others:\n" + game.screen()
        discard_changes(game)


def test_typing_a_key_name_finds_its_command(_g):
    with contextual_game("bn-e2e-custom-find") as game:
        open_editor(game)
        game.type("Tab", delay=0.1)
        assert wait_until(lambda: key_row(game, "Next combat target") == "Tab"), game.screen()
        game.keys("Escape", delay=0.4)
        game.wait_gone(EDITOR)


def test_second_click_on_a_row_rebinds_it(_g):
    with contextual_game("bn-e2e-custom-click") as game:
        open_editor(game)
        lines = game.screen().splitlines()
        y = next(i for i, line in enumerate(lines) if "Center View:" in line)
        x = lines[y].index("Center View:")
        game.click(x, y)
        assert "New key for" not in game.screen(), "the first click only selects"
        game.click(x, y)
        game.wait_for("New key for Center View")
        game.keys("F7", delay=0.4)
        assert wait_until(lambda: key_row(game, "Center View") == "F7"), game.screen()
        discard_changes(game)


def test_main_menu_starts_on_options(_g):
    with contextual_game("bn-e2e-custom-menu") as game:
        open_main_menu(game)
        labels = [row.label for row in menu_rows(game.screen())]
        assert "Options" in labels[0], labels
        assert any("Sidebar Options" in label for label in labels[:4]), labels
        game.keys("Escape", delay=0.4)
        game.wait_gone("MAIN MENU")


def test_cancelling_the_hotbar_picker_keeps_the_slot(_g):
    with contextual_game("bn-e2e-custom-hotbar") as game:
        give(game, "knife_combat")
        settle(game)

        def slot():
            return game.lua("out(gapi.get_avatar():get_value('hotbar_1'))")
        assert game.lua("gapi.get_avatar():set_value('hotbar_1','knife_combat') out('ok')") == ["ok"]
        game.keys("C-t", delay=0.5)
        game.wait_for("Assign which hotbar slot")
        game.keys("1", delay=0.5)
        game.wait_for("Clear the slot")
        game.keys("p", delay=0.5)
        game.wait_for("Put which item")
        game.keys("Escape", delay=0.5)
        game.wait_gone("Put which item")
        assert slot() == ["knife_combat"], "Escape must cancel, not clear"
        game.keys("C-t", delay=0.5)
        game.wait_for("Assign which hotbar slot")
        game.keys("1", delay=0.5)
        game.wait_for("Clear the slot")
        game.keys("c", delay=0.5)
        assert wait_until(lambda: slot() in ([""], [])), "the clear row must empty the slot"


def test_sidebar_editor_answers_the_mouse(_g):
    game = Game(name="bn-e2e-custom-sidebar", options={
        "SAFEMODE": "false", "SHOW_WELCOME": "false", "CONTROL_SCHEME": "modern"})
    try:
        start_new_game(game)
        assert re.search(r"Stats .*\[-\]", game.screen()), game.screen()
        action_menu(game, "Misc", "Sidebar Options")
        game.wait_for("SIDEBAR OPTIONS")
        lines = game.screen().splitlines()
        top = next(i for i, line in enumerate(lines) if "SIDEBAR OPTIONS" in line)
        y = next(i for i in range(top, len(lines)) if lines[i][90:107].strip().startswith("Stats"))
        x = lines[y].index("Stats", 90)
        game.click(x, y)
        assert ">>" in game.screen().splitlines()[y][80:96], "the first click must select the row:\n" + game.screen()
        game.click(x, y)
        game.keys("Escape", delay=0.8)
        game.wait_gone("SIDEBAR OPTIONS")
        assert not re.search(r"Stats .*\[-\]", game.screen()), "the second click must hide the window:\n" + game.screen()
    finally:
        game.close()


TESTS = [test_enter_adds_a_key_and_delete_clears_it, test_adding_a_key_keeps_the_existing_ones,
         test_typing_a_key_name_finds_its_command, test_second_click_on_a_row_rebinds_it,
         test_main_menu_starts_on_options, test_cancelling_the_hotbar_picker_keeps_the_slot,
         test_sidebar_editor_answers_the_mouse]
