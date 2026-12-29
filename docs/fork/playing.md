# Playing and giving feedback

Each fork release carries a Windows zip and a Linux archive. Linux users can also build from
source.

## Windows: download and update

You do not need to build anything on Windows.

1. Open the [latest release](https://github.com/Kenja-mc/Cataclysm-BN/releases/latest) and
   download `BrightNightsOverhaul-windows-x64.zip`.
2. Right-click the zip, choose **Extract All**, and pick a folder you can write to, such as
   `Documents\Games`. Do not use `C:\Program Files`: the game keeps your saves in its own folder.
3. Open the `BrightNightsOverhaul` folder and double-click **Launch Bright Nights.bat**.

If Windows shows "Windows protected your PC", first confirm you downloaded the zip from the
fork's release page above. This build is unsigned. If you trust that source, choose **More
info**, then **Run anyway**. Do not bypass a warning for a download from an unknown source.

### How updates work

| What you do                                                       | What happens                                                                                                                                                                                                                   |
| ----------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Start the game with `Launch Bright Nights.bat`                    | It asks GitHub for the newest release. If that is newer than yours, it shows the new version and a link to what changed, then asks `Update to vX now? [Y/n]`. Press Enter to update, or type `n` to play the version you have. |
| Start it with no internet, or GitHub does not answer in 5 seconds | The game starts without asking anything.                                                                                                                                                                                       |
| Double-click `Update Bright Nights.bat`                           | It checks now and tells you the result, also when you already have the newest version.                                                                                                                                         |
| Start `cataclysm-bn-tiles.exe` directly                           | No update check.                                                                                                                                                                                                               |

An update downloads the new zip, checks it against the release's SHA-256 checksum, unpacks it,
and then swaps the game files. Close the game first. If installation fails, the updater attempts
to restore the old files. If the computer turns off during an update, the next launch restores
them before checking for another update. If recovery cannot finish, the launcher does not start
the game: keep `.bno-update\backup` and the error message, close any game or updater process,
then try again. Do not delete the backup while recovery is incomplete.

### Where your files live

The Windows version keeps everything in its own folder, so the whole folder is your install.

| Folder                                          | What it holds                        | After an update                                                 |
| ----------------------------------------------- | ------------------------------------ | --------------------------------------------------------------- |
| `save\`                                         | your worlds and characters           | kept                                                            |
| `config\`                                       | options, key bindings, font settings | kept                                                            |
| `memorial\`, `graveyard\`                       | records of dead characters           | kept                                                            |
| `templates\`                                    | character templates                  | kept                                                            |
| `font\`                                         | fonts you added                      | kept                                                            |
| `mods\`, `data\mods\`                           | mods                                 | your own mods are kept; the release's mods are replaced         |
| `gfx\`                                          | tilesets                             | your own tilesets are kept; the release's tilesets are replaced |
| `sound\`, `data\sound\`                         | soundpacks                           | your own soundpacks are kept                                    |
| everything else (`data\json\`, the `.exe`, ...) | game files                           | replaced                                                        |

To back up your games, copy `save\` and `config\`. To move the game, move the whole folder. Do
not edit files in `data\json\` or other game folders: an update replaces them.

### The game log

When something goes wrong, the game writes `debug.log` into its config folder. Send that file
with the report.

| System           | Log file                                                                 |
| ---------------- | ------------------------------------------------------------------------ |
| Windows          | `config\debug.log` inside the folder that holds `cataclysm-bn-tiles.exe` |
| Linux, release   | `~/.cataclysm-bn/config/debug.log`                                       |
| Linux, XDG build | `~/.local/share/cataclysm-bn/config/debug.log`                           |

The game folder wins on Windows because that build is portable: saves, options and the log all
live beside the executable.

Use unique folder names for your own mods, tilesets and soundpacks: an entry with the same name
as shipped content belongs to the release and is replaced. The updater refuses links/junctions
in an install being updated; use ordinary folders. A second updater or a running game blocks
installation and recovery.

### Music

The release has no music, because the Otopack soundpack does not allow redistribution. To add it,
download the zip from the
[Otopack BN Mk 2 release](https://github.com/NarandBD/Otopack-BN-Mk-2/releases/tag/sorrynotsorry),
copy the `Otopack+ModsUpdates BN` folder from inside it into the game's `sound\` folder, choose it
under **Options → General → Choose soundpack**, and restart. Updates keep it.

While playing the sound-enabled graphical version, open **Enter → Misc → Sound & volume**.
**Sound** controls all audio; **Music** switches music independently and starts on by default.
The volume rows control music, sound effects, ambience and monster idle sounds from 0 to 100%.
**Monster ambience** starts off: no shipped monster declares an `idle_sound` and no shipped
soundpack has the audio, so a mod must add both before it can be heard. A monster without the
field stays silent even when the switch is on, and the pack must contain the clip or the monster
makes no cue and no marker; setting the volume to 0 turns the cue off completely. Idle sounds never
wake a sleeper or stop an activity. Select a row with Up/Down and change it with Left/Right; Enter
toggles a switch or raises a volume. Changes take effect at once. Press **Escape** to close the
menu and save them.

The mixer plays at most 24 one-shot world sounds at once. Music and looping ambience beds have
separate channels. When the limit is full, a new cue replaces the lowest-priority sound, then the
quietest, then the oldest. Creature idle sounds give way first; on sound builds their map markers
appear only when the cue plays.
The terminal version has no audio and shows “Sound is unavailable in this build.” instead.

**Music follows the game state** is the row below **Music**, on by default. It plays the
soundpack's own `danger`, `vehicle`, `underground`, `night`, `shelter` and `explore` playlists
when the world matches, crossfading between them. Danger starts at once; other changes wait for
the state to settle, danger clears slowly, and sleeping releases or blocks the danger track.
When the `danger` playlist plays, the older danger ambience themes stay quiet. A soundpack
without a context playlist keeps playing `title`, so nothing changes unless it ships one; a pack
still needs `title` for the menu and for that fallback. Turn the row off to keep `title` playing
everywhere.

## Linux: download a release

Download `BrightNightsOverhaul-linux-x64.tar.gz` from the
[latest release](https://github.com/Kenja-mc/Cataclysm-BN/releases/latest), then:

```sh
tar -xzf BrightNightsOverhaul-linux-x64.tar.gz
./BrightNightsOverhaul/cataclysm-launcher
```

The Linux release keeps saves and settings in `~/.cataclysm-bn/`, outside the game folder. There
is no automatic updater on Linux. To update, download the new release, delete the old
`BrightNightsOverhaul` folder (your saves are not in it) and unpack the new one in its place.
`VERSION.txt` in the folder shows the version you have.

## Building from source on Linux

Build the terminal and graphics versions first. The presets need `clang`, `mold` and `ccache`
installed:

```sh
cmake --preset linux-curses
cmake --build --preset linux-curses --target cataclysm-bn
cmake --preset linux-full
cmake --build --preset linux-full --target cataclysm-bn-tiles
```

Then run once from the repository root:

```sh
./bin/install-bno.sh
```

This installs:

- launcher wrappers → `~/.local/bin/bno` (terminal), `~/.local/bin/bno-tiles` (graphics)
- desktop entries → `~/.local/share/applications/` ("Bright Nights Overhaul" for tiles,
  "Bright Nights Overhaul (Curses)" for the terminal version; `--no-curses-entry` leaves the
  terminal version out of the app menu and keeps its `bno` command)
- the app icon and a basepath config at `~/.config/bright-nights-overhaul/basepath`
- the Otopack soundpack (music and ambience) in `data/sound/Otopack+ModsUpdates BN`, downloaded
  with `deno` through upstream's registry bundler. Downloaded audio and its credits stay outside
  version control. Choose it under **Options → General → Choose soundpack**, then restart.
  The game picks it by default only if you never saved another soundpack.

The fork then appears in your app menu next to an upstream Cataclysm-BN install. It uses its
own app id (`io.github.kenja_mc.BrightNightsOverhaul`), commands, saves and settings, so the
two installs do not replace or launch each other. The wrapper resolves the game's data
directory from `BNO_BASEPATH`, the config file, or the current directory.

```sh
bno          # terminal (curses) version
bno-tiles    # tiles version
```

For graphics, launch **Bright Nights Overhaul** from the app menu or run `bno-tiles`.
The `bno` command launches the terminal version, which cannot display tiles.
The graphical version enables tiles by default and selects the bundled UnDeadPeople
tileset (`UNDEAD_PEOPLE_BASE`). Menus are text-based, with item thumbnails in inventory
and pickup lists; check the in-game map to see terrain and creature tiles.
The installed launchers use `~/.local/share/bright-nights-overhaul` for saves. The supplied
graphical build reads settings from `~/.config/bright-nights-overhaul`; the terminal build
reads settings from `~/.local/share/bright-nights-overhaul/config`. Graphics settings
therefore need to be changed in the graphical version.
If you previously disabled tiles in the graphical version, enable **Use tiles** under
**Options → Graphics**; launching it again does not override your saved preference.

The first install copies `~/.local/share/cataclysm-bn` and `~/.config/cataclysm-bn` to the
new locations when these do not exist yet, so existing saves and settings carry over. The old
directories are left unchanged for an upstream Cataclysm-BN install.

Run `./bin/install-bno.sh --uninstall` to remove the fork's launchers and menu entries;
saves and settings stay. To move back to upstream, launch upstream's own
`cataclysm-bn` / `cataclysm-bn-tiles` (or its app-menu entry). To keep playing with the saves
made in the fork, copy `~/.local/share/bright-nights-overhaul` and
`~/.config/bright-nights-overhaul` over the old directories before removing the fork.

## Playtesting

The fork's playtest harness (`tests/e2e/playtest.py`) sets up a scenario and hands you the
game. See `tests/e2e/playtest.py --help` and `OVERHAUL.md` for the full list:

```sh
python3 tests/e2e/playtest.py --list
python3 tests/e2e/playtest.py quick_stack          # your terminal; Ctrl+B D to detach
python3 tests/e2e/playtest.py quick_stack --tiles  # reopen in the tiles window
python3 tests/e2e/playtest.py quick_stack --no-attach  # print the screen and exit
```

Playtests use the terminal version unless you pass `--tiles`. Use that flag when checking
tiles or graphical rendering rather than the terminal map's glyphs.

Each run records a `SESSION.md` in the scenario's data directory (while the game is running) and
archives a copy at `~/.local/share/cataclysm-bn/playtests/<scenario>-<sha>-<date>.md` so the
context (scenario, scheme, commit SHA, checklist, options) is reproducible.

## Recording feedback

**Quick note (one line, no editor):**

```sh
bin/feedback "vehicle box truncation at 80x25" -m "Azimuth readout wraps to the next line on
an 80-char terminal."
```

**Structured entry (opens your editor with a dated skeleton):**

```sh
bin/feedback "quick stack doesn't reach the far rack"
```

Long-form write-ups should follow
[feedback-template.md](feedback-template.md) and be linked from this log.

## What to pay attention to

- **Controls:** WASD + Q E Z C walk and bump-attack; arrow keys aim. Tab/Shift+Tab cycle visible
  hostiles freely in distance/position order with wraparound; `f` attacks an aimed hostile within
  weapon reach, smashes an aimed object or pulps a reachable corpse that can still get up.
  With a loaded gun, any selected corpse opens **Attack the selected tile**: **Fire** is always
  offered, and **Pulp** is added only if the corpse is reachable and can still get up. Canceling
  spends no time; empty aimed ground opens normal gun aiming directly. `F` forces a melee attack;
  fire mode lives in Enter → Combat. Enter groups all actions (Info for character/status screens).
  Ctrl+X opens wait/rest; Shift+X opens the walk/run/crouch/prone menu,
  and `R` turns running on or off. `.` waits a turn like `x`, `N` sleeps, `l` lists items and
  creatures nearby, `k` opens the character sheet, `o` closes a door, `j` jumps a gap, `V` takes or
  leaves a vehicle's controls and F5 quicksaves.
- **Inventory:** `i`, then select an item for Wield/Wear/Eat/Use/Read and other context actions.
  `v` uses an item from the map by its kind. `b` opens crafting from the map and F5 opens it from
  the inventory, even an empty one; Tab or `I`
  opens advanced inventory, and Shift+Tab switches category selection. The advanced-inventory
  footer hint is clickable. `g` picks up a lone item underfoot, or opens the picker for a pile;
  `G` takes everything on the tile beside you, and Ctrl+G lists everything nearby. `u` puts items
  down. In the picker, `g`, Enter or Space confirms and Escape cancels. Quick stack and
  sort pile remain in Enter.
- **Select and interact:** right click or Shift+WASD/QEZC selects a tile without spending time.
  Space acts on that selection. Without a selection, it lists nearby actions with directions
  and highlights the tile of the current row. Jump and Smash need explicit choices (`S` for Smash).
  Space offers Butcher for a corpse underfoot and opens loaded vehicle trunks directly.
  Shift+Space toggles a selected vehicle curtain or lists nearby curtains. `p` opens bionics.
  Smash a bashable tile by aiming at it and pressing `f`, or pick Smash from the Space list; `B`
  opens Butcher.
  Ctrl+WASD/QEZC physically peeks for the normal 200 moves, then returns without clearing selection.
  In Modern curses, Ctrl+C/Z are game chords. Classic keeps normal terminal signals.
- **Mouse:** right click lists everything you can do with a tile without running anything, or
  locks and unlocks a hostile; closing that list keeps the selection. Hover does not replace a locked target.
  Left click uses an adjacent door, item or furniture, or attacks a hostile. On a distant tile the
  first click selects it and shows the path, and a second click goes there and uses it. With a
  hostile in view you take one step per click. Turn off Options → Interface → Click again to go
  and clicks never walk. Classic keeps upstream mouse behavior.
  A mouse's back button does what Escape does where Escape cancels: it leaves a screen, closes a
  list, answers No to a Yes/No prompt, declines to cancel an activity, or cancels a text prompt.
  It does nothing on the map and nothing on the title screen, so a stray press cannot open the
  quit prompt. The button is listed in the Controls screen under Cancel, so a mouse without side
  buttons loses nothing. Classic keeps upstream's keys and clicks. Terminal builds only receive
  the button when the ncurses they were built against supports the extended mouse protocol; the
  tiles build always does.
- **Menus:** Space acts like Enter on the highlighted choice, including No in a confirmation,
  unless the menu already uses Space for another action. Spaces stay literal in text fields.
  In list menus, click once to select a row and double click to act exactly like Enter, including
  any confirmation; right click keeps the row's previous behaviour, which is an action menu only
  where the list already has one. Turn the double click off with Options → Interface → Modern list
  mouse. In trade, the second click marks an item and Enter or Accept confirms the deal. Scrollbar
  clicks never activate a row behind them. Classic keeps its keyboard-only lists. The title
  supports hover and clicking and asks before quitting.
- **HUD:** select **grouped** in Enter → Misc → Sidebar Options for the new right-sidebar layout.
  Weather, Character and Needs move off the map. Existing layouts remain selectable.
  Try Text only, Unicode and Icon font. Make sure that urgent needs, limb health and controls
  survive resizing to 80×25. A watch reveals exact time and a thermometer reveals temperature.
  `h` opens body details (also Enter → Info → Body status). `@` opens the character sheet and `P` the log.
  `F` forces a melee attack; Enter → Combat changes the fire mode. While an activity runs, the
  log's top row names it, its progress and the time left; Options → Interface → Activity line in
  the log turns that off.
  Check vehicle/readout fallbacks at 80×25, driving hints (`ws`/`ad`), and their return to
  `wasd` on release. **Driving dashboard** (`DRIVING_DASHBOARD`, Options → Interface) is off by
  default in terminal and tiles builds: first check the compact reading with it off, then enable
  it in Fusion's existing 32-column Vehicle card and in the floating Vehicle window of a legacy
  labels/grouped layout. The summary keeps speed, unit and compass letter; the body adds a speed
  bar, azimuth, cruise state and target, engine state and strain marks, fuel and battery bars
  with `low`/`empty` words, remote-control status, and aircraft takeoff speed with `lift`/`no lift`.
  Check Fusion at 140×36 or larger; at 80×25, selecting Fusion falls back to grouped. Check that
  the fallback leaves the avatar and vital readings visible. Collapse and move the legacy
  floating window, then disable **Floating HUD windows** to check its fixed-readout fallback.
  Classic and compact layouts retain their old panels with either dashboard setting.
  Compare actual driving, remote control and aircraft with the option off and on: controls,
  configured speed units and action time costs must not change. Check warnings without colour,
  readable labels and complete glyphs with the bundled typeface.
- **Targeting:** gun aiming starts on the reachable hostile and warns about allies in the line of
  fire; check loudness. Map target cycling is selection, not an attack.
- **Crafting:** `b`; opens on recent recipes, "Missing: …", part producer hints (`p`).
- **Look:** ASCII art, colors, map glyphs, box behavior.
- **Sound:** fade-in markers and music/ambience with the Otopack soundpack selected, plus the
  Monster ambience switch and its volume row.

Report bugs and suggestions via `bin/feedback`, and use the [feedback template](feedback-template.md)
when filing anything on GitHub.
