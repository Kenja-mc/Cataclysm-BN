#!/usr/bin/env python3
"""Screenshots of the UI mockup prototypes in the tiles build, for judging the designs side by side.

    python3 tests/e2e/mockup_shots.py [--only opus_a menu-opus_b] [--out DIR] [--rebuild-fixture]

The fixture save is built once with the curses build and kept in --fixture, so later runs only
launch the tiles build: one launch per shot on a private Xvfb display, each with the shot's
HUD_MOCKUP or ENTER_MENU_MOCKUP option. Shots and a labelled contact sheet go to --out.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import tiles  # noqa: E402
from tiles import Session, capture, magick_command  # noqa: E402
from tmux_game import Game, start_new_game  # noqa: E402
from helpers import HELPERS, arena, give, spawn, settle  # noqa: E402
import feature_shots  # noqa: E402

HUDS = [
    ("off", "Current fork HUD"),
    ("opus_a", "Opus A - status ribbon"),
    ("opus_b", "Opus B - numbered cards"),
    ("opus_c", "Opus C - thumbnail first"),
    ("m11a_a", "m11a A - dual rail"),
    ("m11a_b", "m11a B - edge bands"),
    ("m11a_c", "m11a C - lean 80x25"),
    ("m11b_a", "m11b A - pit deck"),
    ("m11b_b", "m11b B - loadout rail"),
    ("m11b_c", "m11b C - cockpit"),
    ("fusion", "Fusion - cards, ribbon and deck"),
    ("map_only", "Map only"),
]
MENUS = [
    ("off", "Current Enter menu"),
    ("opus_a", "Opus A - numbered grid"),
    ("opus_b", "Opus B - two-pane menu"),
    ("m11a_a", "m11a A - command sheet"),
    ("m11a_b", "m11a B - palette + detail"),
    ("m11a_c", "m11a C - keymap grid"),
]
SHOTS = ([dict(id=f"hud-{v}", title=t, keys=[], options={"HUD_MOCKUP": v}) for v, t in HUDS] +
         [dict(id=f"menu-{v}", title=t, keys=[("Return",)], options={"ENTER_MENU_MOCKUP": v})
          for v, t in MENUS])
# One paused turn first: the compass only fills once a turn has seen the monsters.
FIRST_KEYS = [("x",)]

# A 1080p-shaped window: 160x45 cells of the default 11x24 font.
SCREEN = {"TERMINAL_X": "160", "TERMINAL_Y": "45", "CONTROL_SCHEME": "modern"}

# A character with something on every reading: a loaded pistol, a bleeding arm, a bandaged leg,
# thirst, fatigue, pain, carried gear, a few log lines and two hostiles in sight.
STATE_LUA = (
    "local a=gapi.get_avatar() "
    "local gun=a:create_item(ItypeId.new('glock_19'),-1) gun:ammo_set(ItypeId.new('9mm'),12) "
    "local vest=a:create_item(ItypeId.new('kevlar'),-1) a:wear(vest,false) "
    "a:create_item(ItypeId.new('bandages'),-1) a:create_item(ItypeId.new('flashlight'),-1) "
    "a:add_effect(EffectTypeId.new('bleed'),TimeDuration.from_minutes(30),BodyPartTypeId.new('arm_l'),1) "
    "a:add_effect(EffectTypeId.new('bandaged'),TimeDuration.from_hours(2),BodyPartTypeId.new('leg_r'),1) "
    "a:set_thirst(260) a:set_fatigue(220) a:set_pain(12) "
    "local arm=BodyPartTypeId.new('arm_l'):int_id() local leg=BodyPartTypeId.new('leg_r'):int_id() "
    "a:set_part_hp_cur(arm,math.floor(a:get_part_hp_max(arm)*0.35)) "
    "a:set_part_hp_cur(leg,math.floor(a:get_part_hp_max(leg)*0.7)) "
    "a:set_stamina(math.floor(a:get_stamina_max()*0.78)) "
    "gapi.place_monster_at(MonsterTypeId.new('mon_zombie_dog'),here(9,-5)) "
    "gapi.place_monster_at(MonsterTypeId.new('mon_zombie'),here(-10,4)) "
    "gapi.add_msg('You hear a noise outside.') gapi.add_msg('The locker is empty.') "
    "gapi.add_msg('A zombie dog snarls!') "
    "out(a:wield(gun))"
)


def build_fixture(session, dest):
    """Plays the curses build once to save the shared fixture world into `dest`."""
    tiles.tmux_game.ROOT = session.root
    userdir = session.work / "fixture"
    game = Game(name="bn-mockup-fixture", userdir=userdir,
                options={"SAFEMODE": "false", "INITIAL_TIME": "14", "SHOW_WELCOME": "false", "SHOW_TIPS": "false",
                         "CONTROL_SCHEME": "modern"})
    try:
        start_new_game(game)
        game.define_lua(HELPERS)
        arena(game)
        spawn(game, 2, 0, "rag", 4, "f_rack")
        spawn(game, 3, 2, "can_beans", 2, "f_workbench")
        give(game, "jewelry_ring", 2)
        assert game.lua(STATE_LUA) == ["true"], "fixture state failed:\n" + game.screen()
        settle(game)
        assert game.lua("out(gdebug.save_game())") == ["true"], "saving failed:\n" + game.screen()
        saves = [p for p in (userdir / "save").iterdir() if p.is_dir()]
        if len(saves) != 1:
            raise SystemExit(f"expected one saved world, found {saves}")
        if dest.exists():
            shutil.rmtree(dest)
        dest.mkdir(parents=True)
        shutil.copytree(userdir / "config", dest / "config")
        shutil.copytree(userdir / "save", dest / "save")
        (dest / "WORLD").write_text(saves[0].name)
    finally:
        subprocess.run(["tmux", "kill-session", "-t", game.name], stderr=subprocess.DEVNULL, check=False)


def contact_sheet(images, out):
    """Labelled grid of every capture, three across."""
    args = [*magick_command("montage")]
    for png, title in images:
        args += ["-label", title, str(png)]
    args += ["-tile", "3x", "-geometry", "880x+8+8", "-pointsize", "22", "-background", "#111",
             "-fill", "#ddd", str(out)]
    subprocess.run(args, check=True, capture_output=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", default=str(Path(__file__).resolve().parents[2]))
    parser.add_argument("--binary", help="tiles executable")
    parser.add_argument("--vk-icd", help="software Vulkan ICD manifest")
    parser.add_argument("--timeout", type=int, default=180)
    parser.add_argument("--out", default=str(Path.home() / "Projects/gaming/ui-mockup-slides/renders/ingame"))
    parser.add_argument("--fixture", default="/tmp/hud-mockups/fixture-v3", help="cached fixture save")
    parser.add_argument("--rebuild-fixture", action="store_true")
    parser.add_argument("--only", nargs="*", help="shot ids, e.g. hud-opus_a menu-m11a_b")
    args = parser.parse_args()

    out = Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    fixture = Path(args.fixture)
    work = Path(tempfile.mkdtemp(prefix="bn-mockups-"))
    session = Session(args, work, work / "artifacts")
    session.artifacts.mkdir(parents=True, exist_ok=True)
    session.start()
    made, failed = [], []
    try:
        if args.rebuild_fixture or not (fixture / "WORLD").exists():
            build_fixture(session, fixture)
        world = (fixture / "WORLD").read_text().strip()
        for shot in SHOTS:
            if args.only and shot["id"] not in args.only:
                continue
            png = out / f"{shot['id']}.png"
            proc = x11 = None
            started = time.monotonic()
            try:
                proc, x11, window, run = feature_shots.launch(session, shot["id"], {**SCREEN, **shot["options"]},
                                                              work, (fixture, world))
                # Off the window: a pointer over the map opens the hover look popup.
                x11.focus(window, 1915, 1195)
                for keys in FIRST_KEYS + shot["keys"]:
                    x11.key(*keys, delay=0.6)
                time.sleep(1.5)
                capture(session.display, window, png)
                made.append((png, shot["title"]))
                print(f"ok   {shot['id']} -> {png} ({time.monotonic() - started:.0f}s)")
            except Exception as error:  # one broken prototype must not lose the rest
                failed.append((shot["id"], str(error)))
                print(f"FAIL {shot['id']}: {error}  (logs: {work / shot['id']})")
            finally:
                if proc is not None:
                    proc.terminate()
                    try:
                        proc.wait(timeout=20)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                if x11 is not None:
                    x11.close()
    finally:
        session.close()
    if made and not args.only:
        contact_sheet(made, out / "contact-sheet.png")
        print(f"contact sheet -> {out / 'contact-sheet.png'}")
    print(f"{len(made)} captured, {len(failed)} failed; work dir {work}")
    for name, error in failed:
        print(f"  {name}: {error}")
    if not failed:
        shutil.rmtree(work, ignore_errors=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
