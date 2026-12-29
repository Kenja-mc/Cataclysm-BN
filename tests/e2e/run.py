#!/usr/bin/env python3
"""End-to-end checks for the overhaul, played through the real curses binary in tmux.

Each feature module exposes its own `TESTS`. A test that takes `g` runs on the runner's
main game; a test that needs other options borrows the game for its option profile from
fixtures.py, which keeps the most recently used games alive.

  python3 tests/e2e/run.py                    whole suite, parallel when the machine allows
  python3 tests/e2e/run.py <substring>...      only tests whose name contains one of these
  python3 tests/e2e/run.py --list              every registered test once, with its module
  python3 tests/e2e/run.py --tier=smoke        one representative test per green module
  python3 tests/e2e/run.py --tier=full         every test (the default)
  python3 tests/e2e/run.py --parallel=N        N processes, each with its own games
  python3 tests/e2e/run.py --serial            one process (same as --parallel=1)
  python3 tests/e2e/run.py --shard=I/N         CI: shard I of N, balanced by durations.json
  python3 tests/e2e/run.py --durations=PATH    record per-test seconds for the shard split
  python3 tests/e2e/run.py --check-durations   exit 1 when a test has no recorded duration
  python3 tests/e2e/run.py --serial --keep     leave the main game running for inspection

SIGTERM, SIGINT and SIGHUP stop every tmux game this run started; a parallel parent also
stops the shards it started, and each shard stops only its own games. `--serial --keep` still
leaves its game running, and prints how to attach to it.
"""
import json
import os
import shutil
import sys
import tempfile
import time
import traceback
from contextlib import nullcontext
from pathlib import Path
from subprocess import CalledProcessError

from fixtures import LIVE_GAMES_PER_RUN, shared_game
from helpers import HELPERS, settle
from tmux_game import (Game, close_owned_games, install_signal_handlers, on_cleanup,
                       on_shutdown, remove_cleanup_hook, remove_shutdown_hook, start_new_game)

from onboarding import TESTS as ONBOARDING_TESTS
from movement import TESTS as MOVEMENT_TESTS
from menus import TESTS as MENUS_TESTS
from world_hub import TESTS as WORLD_HUB_TESTS
from global_search import TESTS as GLOBAL_SEARCH_TESTS
from items import TESTS as ITEMS_TESTS
from unpack_flow import TESTS as UNPACK_FLOW_TESTS
from storage import TESTS as STORAGE_TESTS
from crafting import TESTS as CRAFTING_TESTS
from hud_boxes import TESTS as HUD_BOXES_TESTS
from hud_windows import TESTS as HUD_WINDOWS_TESTS
from map_view import TESTS as MAP_VIEW_TESTS
from combat import TESTS as COMBAT_TESTS
from sound_feedback import TESTS as SOUND_FEEDBACK_TESTS
from monster_ambience import TESTS as MONSTER_AMBIENCE_TESTS
from activity_line import TESTS as ACTIVITY_LINE_TESTS
from sound_menu import TESTS as SOUND_MENU_TESTS
from dynamic_music import TESTS as DYNAMIC_MUSIC_TESTS
from music_fallback import TESTS as MUSIC_FALLBACK_TESTS
from safemode import TESTS as SAFEMODE_TESTS
from char_creation import TESTS as CHAR_CREATION_TESTS
from fluid_grid import TESTS as FLUID_GRID_TESTS
from river_barges import TESTS as RIVER_BARGES_TESTS
from vehicle_box import TESTS as VEHICLE_BOX_TESTS
from remote_vehicle import TESTS as REMOTE_VEHICLE_TESTS
from driving_dashboard import TESTS as DRIVING_DASHBOARD_TESTS
from click_again import TESTS as CLICK_AGAIN_TESTS
from cursor_panning import TESTS as CURSOR_PANNING_TESTS
from npc_palette import TESTS as NPC_PALETTE_TESTS
from hud_sidebar import TESTS as HUD_SIDEBAR_TESTS
from construction_tab import TESTS as CONSTRUCTION_TAB_TESTS
from dispose_menu import TESTS as DISPOSE_MENU_TESTS
from fire_feedback import TESTS as FIRE_FEEDBACK_TESTS
from keyhints_small import TESTS as KEYHINTS_SMALL_TESTS
from context_keyhints import TESTS as CONTEXT_KEYHINTS_TESTS
from safe_mode_sleep import TESTS as SAFE_MODE_SLEEP_TESTS
from vehicle_memory import TESTS as VEHICLE_MEMORY_TESTS
from aim_reticle import TESTS as AIM_RETICLE_TESTS
from aimed_attack import TESTS as AIMED_ATTACK_TESTS
from shot_preview import TESTS as SHOT_PREVIEW_TESTS
from safe_click import TESTS as SAFE_CLICK_TESTS
from customize_controls import TESTS as CUSTOMIZE_CONTROLS_TESTS
from map_mouse import TESTS as MAP_MOUSE_TESTS
from mouse_prompts import TESTS as MOUSE_PROMPTS_TESTS
from inventory_mouse import TESTS as INVENTORY_MOUSE_TESTS
from pickup_flow import TESTS as PICKUP_FLOW_TESTS
from overload_notice import TESTS as OVERLOAD_NOTICE_TESTS
from numbered_rows_terminal import TESTS as NUMBERED_ROWS_TERMINAL_TESTS
from modern_map_controls import TESTS as MODERN_MAP_CONTROLS_TESTS
from modern_keys import TESTS as MODERN_KEYS_TESTS
from options_menu import TESTS as OPTIONS_MENU_TESTS
from inventory_hub import TESTS as INVENTORY_HUB_TESTS
from state_channel import TESTS as STATE_CHANNEL_TESTS
from map_overlays import TESTS as MAP_OVERLAYS_TESTS
from container_highlight import TESTS as CONTAINER_HIGHLIGHT_TESTS
from contextual_hub import TESTS as CONTEXTUAL_HUB_TESTS
from grouped_controls import TESTS as GROUPED_CONTROLS_TESTS
from hud_status import TESTS as HUD_STATUS_TESTS
from world_presets import TESTS as WORLD_PRESETS_TESTS
from interaction_routes import TESTS as INTERACTION_ROUTES_TESTS
from tutorial_routes import TESTS as TUTORIAL_ROUTES_TESTS
from grouped_sidebar import TESTS as GROUPED_SIDEBAR_TESTS
from hud_fusion import TESTS as HUD_FUSION_TESTS
from npc_talk import TESTS as NPC_TALK_TESTS
from unbound_mouse import TESTS as UNBOUND_MOUSE_TESTS
from menu_scrollbars import TESTS as MENU_SCROLLBARS_TESTS
from overmap_controls import TESTS as OVERMAP_CONTROLS_TESTS
from target_lock import TESTS as TARGET_LOCK_TESTS
from numeric_invkeys import TESTS as NUMERIC_INVKEYS_TESTS
from wear_refresh import TESTS as WEAR_REFRESH_TESTS
from wear_preview import TESTS as WEAR_PREVIEW_TESTS
from creation_crafting_mouse import TESTS as CREATION_CRAFTING_MOUSE_TESTS
from keybinding_search import TESTS as KEYBINDING_SEARCH_TESTS
from mouse_side_buttons import TESTS as MOUSE_SIDE_BUTTONS_TESTS
from pulp_key import TESTS as PULP_KEY_TESTS
from known_locks import TESTS as KNOWN_LOCKS_TESTS
from vehicle_mouse import TESTS as VEHICLE_MOUSE_TESTS
from advanced_armor_mouse import TESTS as ADVANCED_ARMOR_MOUSE_TESTS
from help_score_mouse import TESTS as HELP_SCORE_MOUSE_TESTS
from menu_space import TESTS as MENU_SPACE_TESTS
from list_mouse import TESTS as LIST_MOUSE_TESTS
from status_mouse import TESTS as STATUS_MOUSE_TESTS
from utility_mouse import TESTS as UTILITY_MOUSE_TESTS
from info_mouse import TESTS as INFO_MOUSE_TESTS
from trade_mouse import TESTS as TRADE_MOUSE_TESTS
from fork_guide_and_mods import TESTS as FORK_GUIDE_AND_MODS_TESTS
from action_feedback import TESTS as ACTION_FEEDBACK_TESTS
from action_costs import TESTS as ACTION_COSTS_TESTS

from title_wordmark import TESTS as TITLE_WORDMARK_TESTS
MODULES = [
    ("title_wordmark", TITLE_WORDMARK_TESTS),
    ("onboarding", ONBOARDING_TESTS),
    ("movement", MOVEMENT_TESTS),
    ("menus", MENUS_TESTS),
    ("world_hub", WORLD_HUB_TESTS),
    ("global_search", GLOBAL_SEARCH_TESTS),
    ("items", ITEMS_TESTS),
    ("unpack_flow", UNPACK_FLOW_TESTS),
    ("storage", STORAGE_TESTS),
    ("crafting", CRAFTING_TESTS),
    ("hud_boxes", HUD_BOXES_TESTS),
    ("hud_windows", HUD_WINDOWS_TESTS),
    ("map_view", MAP_VIEW_TESTS),
    ("combat", COMBAT_TESTS),
    ("sound_feedback", SOUND_FEEDBACK_TESTS),
    ("monster_ambience", MONSTER_AMBIENCE_TESTS),
    ("activity_line", ACTIVITY_LINE_TESTS),
    ("sound_menu", SOUND_MENU_TESTS),
    ("dynamic_music", DYNAMIC_MUSIC_TESTS),
    ("music_fallback", MUSIC_FALLBACK_TESTS),
    ("safemode", SAFEMODE_TESTS),
    ("char_creation", CHAR_CREATION_TESTS),
    ("fluid_grid", FLUID_GRID_TESTS),
    ("river_barges", RIVER_BARGES_TESTS),
    ("vehicle_box", VEHICLE_BOX_TESTS),
    ("remote_vehicle", REMOTE_VEHICLE_TESTS),
    ("driving_dashboard", DRIVING_DASHBOARD_TESTS),
    ("click_again", CLICK_AGAIN_TESTS),
    ("customize_controls", CUSTOMIZE_CONTROLS_TESTS),
    ("cursor_panning", CURSOR_PANNING_TESTS),
    ("npc_palette", NPC_PALETTE_TESTS),
    ("hud_sidebar", HUD_SIDEBAR_TESTS),
    ("construction_tab", CONSTRUCTION_TAB_TESTS),
    ("dispose_menu", DISPOSE_MENU_TESTS),
    ("fire_feedback", FIRE_FEEDBACK_TESTS),
    ("keyhints_small", KEYHINTS_SMALL_TESTS),
    ("context_keyhints", CONTEXT_KEYHINTS_TESTS),
    ("safe_mode_sleep", SAFE_MODE_SLEEP_TESTS),
    ("vehicle_memory", VEHICLE_MEMORY_TESTS),
    ("aim_reticle", AIM_RETICLE_TESTS),
    ("aimed_attack", AIMED_ATTACK_TESTS),
    ("shot_preview", SHOT_PREVIEW_TESTS),
    ("safe_click", SAFE_CLICK_TESTS),
    ("map_mouse", MAP_MOUSE_TESTS),
    ("mouse_prompts", MOUSE_PROMPTS_TESTS),
    ("inventory_mouse", INVENTORY_MOUSE_TESTS),
    ("pickup_flow", PICKUP_FLOW_TESTS),
    ("overload_notice", OVERLOAD_NOTICE_TESTS),
    ("numbered_rows_terminal", NUMBERED_ROWS_TERMINAL_TESTS),
    ("modern_map_controls", MODERN_MAP_CONTROLS_TESTS),
    ("modern_keys", MODERN_KEYS_TESTS),
    ("options_menu", OPTIONS_MENU_TESTS),
    ("fork_guide_and_mods", FORK_GUIDE_AND_MODS_TESTS),
    ("inventory_hub", INVENTORY_HUB_TESTS),
    ("state_channel", STATE_CHANNEL_TESTS),
    ("map_overlays", MAP_OVERLAYS_TESTS),
    ("container_highlight", CONTAINER_HIGHLIGHT_TESTS),
    ("contextual_hub", CONTEXTUAL_HUB_TESTS),
    ("grouped_controls", GROUPED_CONTROLS_TESTS),
    ("hud_status", HUD_STATUS_TESTS),
    ("interaction_routes", INTERACTION_ROUTES_TESTS),
    ("tutorial_routes", TUTORIAL_ROUTES_TESTS),
    ("grouped_sidebar", GROUPED_SIDEBAR_TESTS),
    ("hud_fusion", HUD_FUSION_TESTS),
    ("npc_talk", NPC_TALK_TESTS),
    ("unbound_mouse", UNBOUND_MOUSE_TESTS),
    ("menu_scrollbars", MENU_SCROLLBARS_TESTS),
    ("overmap_controls", OVERMAP_CONTROLS_TESTS),
    ("target_lock", TARGET_LOCK_TESTS),
    ("numeric_invkeys", NUMERIC_INVKEYS_TESTS),
    ("wear_refresh", WEAR_REFRESH_TESTS),
    ("wear_preview", WEAR_PREVIEW_TESTS),
    ("creation_crafting_mouse", CREATION_CRAFTING_MOUSE_TESTS),
    ("keybinding_search", KEYBINDING_SEARCH_TESTS),
    ("mouse_side_buttons", MOUSE_SIDE_BUTTONS_TESTS),
    ("pulp_key", PULP_KEY_TESTS),
    ("known_locks", KNOWN_LOCKS_TESTS),
    ("vehicle_mouse", VEHICLE_MOUSE_TESTS),
    ("advanced_armor_mouse", ADVANCED_ARMOR_MOUSE_TESTS),
    ("help_score_mouse", HELP_SCORE_MOUSE_TESTS),
    ("menu_space", MENU_SPACE_TESTS),
    ("list_mouse", LIST_MOUSE_TESTS),
    ("status_mouse", STATUS_MOUSE_TESTS),
    ("utility_mouse", UTILITY_MOUSE_TESTS),
    ("info_mouse", INFO_MOUSE_TESTS),
    ("trade_mouse", TRADE_MOUSE_TESTS),
    ("action_feedback", ACTION_FEEDBACK_TESTS),
    ("action_costs", ACTION_COSTS_TESTS),
    ("world_presets", WORLD_PRESETS_TESTS),
]

MODULE_OF = {test: name for name, tests in MODULES for test in tests}
TESTS = [test for _, tests in MODULES for test in tests]

SMOKE = [
    "test_second_click_goes_and_opens_a_far_door",
    "test_enter_adds_a_key_and_delete_clears_it",
    "test_death_mode_choice",
    "test_title_wordmark_visible_on_80x25",
    "test_wait_keeps_position",
    "test_rounded_frames",
    "test_folded_families",
    "test_first_aid_kit_opens_one_take_list",
    "test_quick_stack_not_through_windows",
    "test_crafting_opens_on_content",
    "test_readable_map_glyphs",
    "test_enemy_edge_arrows_off",
    "test_magnet_pull_through_monster",
    "test_sound_marker_fading",
    "test_sound_menu_curses_unavailable",
    "test_idle_sound_needs_the_data_field_and_rerolls_its_cooldown",
    "test_activity_line_names_progress_and_time_left",
    "test_smart_safe_mode_horde",
    "test_char_creation_overview_fits_small_terminal",
    "test_partial_grid_transfer_keeps_the_rest",
    "test_vehicle_box_aircraft",
    "test_remote_vehicle_controls_menu",
    "test_cursor_panning_off",
    "test_follower_palette_option_off_keeps_the_old_menu",
    "test_modern_reaches_sidebar_options_from_the_menu",
    "test_construction_opens_on_content",
    "test_modern_dispose_empty_filter_explains_and_recovers",
    "test_fire_feedback_no_ranged_weapon",
    "test_controls_strip_shows_on_80x25",
    "test_classic_wait_and_safe_mode_keep_upstream_interface",
    "test_memory_behind_moved_vehicle",
    "test_arrow_keys_aim_and_attack",
    "test_safe_click_option_off",
    "test_hover_inspects_without_acting",
    "test_right_click_opens_item_actions",
    "test_g_again_picks_up_the_highlighted_item",
    "test_options_reset_to_default",
    "test_classic_inventory_has_no_craft_hub",
    "test_contextual_no_selection_lists_nearby_actions",
    "test_grouped_distant_melee_selection_never_redirects_or_walks",
    "test_status_short_narrow_fallback_retains_needs",
    "test_contextual_left_click_opens_and_closes_without_walking",
    "test_classic_tutorial_preserves_classic_controls",
    "test_grouped_sidebar_layout_has_no_map_overlays",
    "test_unbound_mouse_wheel_is_silent",
    "test_uilist_scrollbar_jumps_and_arrows",
    "test_m_toggles_overmap_without_travel",
    "test_f_without_selection_attacks_an_adjacent_enemy",
    "test_modern_reassign_accepts_digit_and_digit_selects_item",
    "test_wear_moves_shirt_into_worn_and_keeps_menu_open",
    "test_modern_crafting_scrollbar_moves_selection_without_crafting",
    "test_letters_search_keybindings_after_scrolling",
    "test_modern_attack_pulps_the_chosen_corpse",
    "test_world_page_draws_tab_content_inline",
    "test_world_defaults_unchanged_without_preset",
    "test_click_selects_a_row_in_a_categorized_menu",
]
SMOKE_TESTS = [test for test in TESTS if test.__name__ in SMOKE]


def list_tests():
    seen = {}
    for test in TESTS:
        assert test.__name__ not in seen, f"{test.__name__} is registered twice"
        seen[test.__name__] = MODULE_OF[test]
    missing = sorted(name for name in SMOKE if name not in seen)
    assert not missing, f"the smoke tier names unregistered tests: {missing}"
    durations = recorded_durations()
    for test in TESTS:
        seconds = durations.get(test.__name__)
        print(f"{MODULE_OF[test]:<18} {test.__name__:<58} "
              f"{'-' if seconds is None else f'{seconds:.1f}s'}")
    print(f"{len(TESTS)} tests, {len({MODULE_OF[t] for t in TESTS})} modules, "
          f"{len(SMOKE_TESTS)} in the smoke tier")


DURATIONS = Path(__file__).with_name("durations.json")


def recorded_durations():
    try:
        return json.loads(DURATIONS.read_text())
    except (OSError, ValueError):
        return {}


def missing_durations():
    durations = recorded_durations()
    return [test.__name__ for test in TESTS if test.__name__ not in durations]


def report_missing_durations():
    missing = missing_durations()
    if not missing:
        return
    print(f"{len(missing)} registered tests have no recorded duration:", file=sys.stderr)
    for name in missing:
        print(f"  {name}", file=sys.stderr)


def shard_of(tests, index, count):
    if count == 1:
        return list(tests)
    durations = recorded_durations()
    default = sorted(durations.values())[len(durations) // 2] if durations else 30.0
    bins = [[] for _ in range(count)]
    loads = [0.0] * count
    for test in sorted(tests, key=lambda t: -durations.get(t.__name__, default)):
        lightest = min(range(count), key=loads.__getitem__)
        bins[lightest].append(test)
        loads[lightest] += durations.get(test.__name__, default)
    order = {test: n for n, test in enumerate(tests)}
    return sorted(bins[index], key=order.__getitem__)


SHARD_STOP_SECONDS = 120
SHARD_KILL_SECONDS = 10


def _shard_children(parent):
    if not os.path.isdir("/proc"):
        return []
    script = str(Path(__file__).resolve()).encode()
    invoked = str(__file__).encode()
    marker = b"--shard="
    children = []
    for entry in os.listdir("/proc"):
        if not entry.isdigit():
            continue
        try:
            stat = Path(f"/proc/{entry}/stat").read_text()
            argv = Path(f"/proc/{entry}/cmdline").read_bytes()
        except OSError:
            continue
        fields = stat.rsplit(")", 1)[1].split()
        if len(fields) < 20 or fields[0] == "Z" or fields[1] != str(parent):
            continue
        if marker in argv and (script in argv or invoked in argv):
            children.append((int(entry), fields[19]))
    return children


def _shard_alive(pid, started):
    try:
        stat = Path(f"/proc/{pid}/stat").read_text()
    except OSError:
        return False
    fields = stat.rsplit(")", 1)[1].split()
    return len(fields) >= 20 and fields[0] != "Z" and fields[19] == started


def run_parallel(count, forward):
    import signal
    import subprocess
    import threading
    logs = Path(tempfile.mkdtemp(prefix="bn-e2e-parallel-"))
    processes = {}
    threads = []
    stopping = []

    def stop_shards():
        if stopping:
            return
        stopping.append(True)
        shards = _shard_children(os.getpid())
        for pid, started in shards:
            if not _shard_alive(pid, started):
                continue
            try:
                os.kill(pid, signal.SIGTERM)
            except OSError:
                continue
        pending = [(pid, started) for pid, started in shards
                   if _shard_alive(pid, started)]
        deadline = time.time() + SHARD_STOP_SECONDS
        while pending and time.time() < deadline:
            pending = [(pid, started) for pid, started in pending if _shard_alive(pid, started)]
            time.sleep(0.05)
        for pid, started in pending:
            if not _shard_alive(pid, started):
                continue
            try:
                os.kill(pid, signal.SIGKILL)
            except OSError:
                continue
        kill_deadline = time.time() + SHARD_KILL_SECONDS
        pending = [(pid, started) for pid, started in pending if _shard_alive(pid, started)]
        while pending and time.time() < kill_deadline:
            pending = [(pid, started) for pid, started in pending if _shard_alive(pid, started)]
            time.sleep(0.05)

    hook = on_shutdown(stop_shards)
    drop_logs = on_cleanup(lambda: shutil.rmtree(logs, ignore_errors=True))
    try:
        for index in range(count):
            durations = logs / f"shard-{index}.json"
            process = subprocess.Popen(
                [sys.executable, __file__, f"--shard={index}/{count}", f"--durations={durations}", *forward],
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1,
                env={**os.environ, "BN_E2E_SHARD_CHILD": "1",
                     "BN_E2E_LIVE_GAMES": str(LIVE_GAMES_PER_RUN // count)})
            processes[index] = (process, durations)

            def pump(shard, stream=process.stdout):
                for line in stream:
                    print(f"[{shard}] {line}", end="")
            thread = threading.Thread(target=pump, args=(index,), daemon=True)
            threads.append(thread)
            thread.start()
        failed = 0
        merged = {}
        for index, (process, durations) in processes.items():
            while True:
                try:
                    code = process.wait(timeout=0.1)
                    break
                except subprocess.TimeoutExpired:
                    continue
            if code:
                failed += 1
            if durations.exists():
                merged.update(json.loads(durations.read_text()))
        for thread in threads:
            thread.join()
        wanted = next((a.split("=", 1)[1] for a in forward if a.startswith("--durations=")), "")
        if wanted:
            Path(wanted).write_text(json.dumps(merged, indent=1, sort_keys=True) + "\n")
        print(f"{count} shards finished, {failed} failed")
        return 1 if failed else 0
    finally:
        try:
            stop_shards()
        finally:
            remove_shutdown_hook(hook)
            remove_cleanup_hook(drop_logs)
            shutil.rmtree(logs, ignore_errors=True)


def default_setup(game):
    settle(game)
    assert game.lua("gapi.get_avatar():set_mutation(MutationBranchId.new('DEBUG_STORAGE')) out('ok')") == ["ok"]


MAX_PROCESSES = 4


def default_parallel():
    return min(2, max(1, (os.cpu_count() or 1) // 4))


def smoke_parallel():
    return 2


def main():
    install_signal_handlers()
    args = sys.argv[1:]
    keep = "--keep" in args
    if "--help" in args or "-h" in args:
        print(__doc__)
        return 0
    if any(a in ("--parallel", "--shard", "--durations", "--tier") for a in args):
        sys.exit("use --parallel=N, --shard=I/N, --durations=PATH and --tier=smoke|full")
    known = ("--keep", "--list", "--serial", "--tier=", "--parallel=", "--shard=", "--durations=",
             "--check-durations")
    unknown = [a for a in args if a.startswith("-") and not a.startswith(known)]
    if unknown:
        sys.exit(f"unknown option {unknown[0]}; see --help")
    if "--check-durations" in args:
        report_missing_durations()
        return 1 if missing_durations() else 0
    if "--list" in args:
        list_tests()
        return 0
    tier = next((a.split("=", 1)[1] for a in args if a.startswith("--tier=")), "full")
    if tier not in ("smoke", "full"):
        sys.exit("--tier must be smoke or full")
    wanted = [a for a in args if not a.startswith("--")]
    if wanted and not any(any(w in t.__name__ for w in wanted) for t in TESTS):
        sys.exit("no tests match the requested names")
    serial = "--serial" in args
    forward = [a for a in args if a not in ("--serial",)]
    parallel = next((a.split("=", 1)[1] for a in args if a.startswith("--parallel=")), None)
    if any(a.startswith("--shard=") for a in args) and (parallel is not None or serial):
        sys.exit("--shard cannot be combined with --parallel or --serial")
    if parallel is None and not serial and not any(a.startswith("--shard=") for a in args) and not keep:
        parallel = str(smoke_parallel() if tier == "smoke" else default_parallel())
    if parallel is not None:
        try:
            count = int(parallel)
        except ValueError:
            sys.exit("--parallel must be a positive integer")
        if count < 1:
            sys.exit("--parallel must be a positive integer")
        if count > MAX_PROCESSES:
            sys.exit(f"--parallel is limited to {MAX_PROCESSES}: each game holds about 900 MB")
        if count > 1:
            forward = [a for a in forward if not a.startswith("--parallel=")]
            if keep:
                sys.exit("--keep needs --serial, because the parallel parent exits with its shards")
            report_missing_durations()
            return run_parallel(count, forward)
        forward = [a for a in forward if not a.startswith("--parallel=")]
    shard = next((a for a in forward if a.startswith("--shard=")), "")
    if shard:
        index, count = (int(v) for v in shard.split("=", 1)[1].split("/"))
        if not 0 <= index < count:
            sys.exit(f"{shard}: the index must be below the shard count")
        if not os.environ.get("BN_E2E_SHARD_CHILD"):
            report_missing_durations()
    else:
        index, count = 0, 1
    record = next((a.split("=", 1)[1] for a in forward if a.startswith("--durations=")), "")
    pool = TESTS if tier == "full" else SMOKE_TESTS
    chosen = shard_of(pool, index, count)
    if wanted:
        chosen = [t for t in chosen if any(w in t.__name__ for w in wanted)]
    if not chosen:
        if record:
            Path(record).write_text("{}\n")
        print("0/0 passed")
        return 0
    os.environ.pop("TMUX", None)
    socket_dir = tempfile.mkdtemp(prefix="bn-e2e-tmux-")
    os.environ["TMUX_TMPDIR"] = socket_dir
    if keep:
        os.environ["BN_E2E_KEEP"] = "1"
        g = Game(options={"SAFEMODE": "false", "SOUND_MARKER_TURNS": "3"})
        start_new_game(g)
        settle(g)
        g.define_lua(HELPERS)
        assert g.lua("gapi.get_avatar():set_mutation(MutationBranchId.new('DEBUG_STORAGE')) out('ok')") == ["ok"]
    else:
        def drop_socket_dir():
            shutil.rmtree(socket_dir, ignore_errors=True)

        hook = on_cleanup(drop_socket_dir)
        try:
            return run_tests(chosen, record=record)
        finally:
            remove_cleanup_hook(hook)
            close_owned_games()
            drop_socket_dir()
    try:
        failures = run_tests(chosen, g, record)
    finally:
        print(f"Kept game: env -u TMUX TMUX_TMPDIR={socket_dir} tmux -L default attach-session -t {g.name}")
        print(f"User directory: {g.userdir}")
    return failures


def run_tests(chosen, g=None, record=""):
    failures = 0
    timings = {}
    for test in chosen:
        started = time.time()
        try:
            context = nullcontext(g) if g is not None else shared_game(
                "bn-e2e", options={"SAFEMODE": "false", "SOUND_MARKER_TURNS": "3"},
                define=HELPERS, setup=default_setup)
            with context as game:
                try:
                    game.dismiss_error_popup()
                    test(game)
                except Exception:
                    try:
                        print(game.screen())
                    except CalledProcessError as error:
                        print(f"tmux game unavailable: {error.stderr or error}")
                    raise
            print(f"PASS {test.__name__} ({time.time() - started:.1f}s)")
            timings[test.__name__] = round(time.time() - started, 1)
        except Exception:
            failures += 1
            print(f"FAIL {test.__name__}")
            traceback.print_exc()
            if g is not None:
                try:
                    g.keys("Escape", delay=0.5)
                    g.dismiss_error_popup()
                except CalledProcessError as error:
                    print(f"kept tmux game unavailable: {error.stderr or error}")
    if record:
        Path(record).write_text(json.dumps(timings, indent=1, sort_keys=True) + "\n")
        print(f"recorded {len(timings)} test durations to {record}")
    ran = len(chosen)
    print(f"{ran - failures}/{ran} passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
