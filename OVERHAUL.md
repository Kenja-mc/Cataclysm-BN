# Bright Nights: Overhaul fork

This is a fork of [Cataclysm: Bright Nights](https://github.com/cataclysmbn/Cataclysm-BN) that tries to
make the game easier to pick up. The simulation, content and tone stay the same: same world, same
items, same zombies. The changes are to the controls, the look of the interface and the busywork
around managing items.

Controls and gameplay information must work in both the curses and tiles builds; purely cosmetic
visuals may be tiles-only. Current exceptions: numbered list rows (tiles only).

Branched from `cataclysmbn/Cataclysm-BN@d14e047`; for the last merged upstream commit, run
`git merge-base main upstream/main`.

Screenshots: [docs/fork/visual-changes.md](docs/fork/visual-changes.md). Changes by date:
[CHANGELOG-OVERHAUL.md](CHANGELOG-OVERHAUL.md).

## Controls

Modern uses a few control families instead of a separate primary key for every menu. **WASD**
walks, with **Q E Z C** for diagonals; the numpad also walks. Walk into an enemy to attack it.
The same direction keys move cursors in look mode, targeting and the overmap, and answer
direction prompts. Modern opens look mode from **Enter → Look**. Top-row numbers do not move you on
the map.

- **Enter — general actions.** All existing action categories remain available here, including
  construction, storage, talking and equipment. **Info** holds body status, missions, morale and
  the other status screens; **`@`** opens the character sheet and **`P`** the message log directly.
  **Misc → Sidebar Options** moves, hides and reorders the sidebar panels.
- **`M` — World page (Modern).** Missions, factions, zones and scores are numbered tabs on one
  page, and the active tab's own screen is drawn in place: switching tabs never closes the page.
  **1**-**4** switch tabs; Left/Right (including the arrow keys) move between tabs; **Tab** and
  **Shift+Tab** switch the tab's own inner pages; **Esc** returns to play, after the zone save
  prompt when zones were edited; **?** lists the page's keys. The page's own keys win, so bind a
  screen action to a different key if it lands on a number, a direction, Tab, Enter or Esc.
  The four screens stay bindable actions for Classic and custom layouts; Modern binds none of
  them, and plain **z/x/c/v** trigger nothing. Zones can still be added, edited, enabled,
  reordered and shown on the map from the Zones tab, with the zone screen's own keys.
  In the **quiet** and **fusion** layouts the same page lives in the HUD column: its tab strip
  sits at the top of the sidebar, **1**-**4** and Left/Right switch tabs, Up/Down move the list,
  **Enter** opens the full page when the details need the room, and **Esc** returns to play and
  remembers the tab. The list fills the column; the split panes stay on the full page.
- **`i` — inventory and equipment.** Select an item to open its context menu for **Wield**,
  **Wear**, **Eat**, **Use**, **Read** and other item actions. The menu shows its local shortcuts.
  Each row also shows, dimmed after the label, the action's time and main effect: **Wear**
  adds the worst encumbrance change, **Wield** names where the held weapon goes (red when it
  drops), **Eat** the calories, quench and joy, and **Read**, **Unload** and **Disassemble** their
  time, with `can't undo` on disassembly. Options → Interface → **Show action costs in item
  menus**; on in Modern, off in Classic.
  **`v`** uses an item from the map by its kind: wield, wear, eat, read, unload or activate.
  Press **F5 Craft** inside inventory to craft, even when the inventory is empty.
  **Tab** or **`I`** opens advanced inventory from this screen; **Shift+Tab** switches category
  selection.
  The footer's advanced-inventory hint is clickable in both schemes; Classic keeps its keys.
- **Numbered rows** (tiles build, Modern; off by default). Enable Options → Graphics →
  **Numbered list rows** to print `1`–`9` beside the first nine visible rows and `0`
  beside the tenth in menus that do not use digits for input. A number moves the highlight to
  the row printed with it;
  **Enter** confirms. That covers inventory and the other item pickers, both pickup lists, Enter's
  action groups, the item-action menu, help and the other uilist screens, plus the construction
  and options lists. Inventory and pickup item rows show thumbnails beside the numbers.
  Scrolling renumbers, so the numbers always name visible rows; rows past ten remain reachable
  by their letters, navigation keys and the mouse wheel. Existing letter shortcuts keep working.
  Lists where digits already choose something keep those digits: the use and drop amount lists,
  trade, menus that assign a digit to an entry (reading and training choices), advanced inventory,
  where digits pick the source area, and missions on the World page, where digits switch tabs.
  With numbered rows enabled, the pickup amount prompt moves to **`#`** in both pickup menus.
  Numeric inventory shortcuts yield to row numbers
  in numbered lists, which show a free letter instead; the Reassign prompt asks for a letter and
  Swap Inventory Letters omits digits in this mode. Turning the option off removes the numbers
  and restores digit shortcuts and typed pickup counts. Classic and the terminal build get no
  row numbers or new digit keys.
- **Space — the obvious action.** With a tile selected (mouse hover or click, arrow aim, or a
  Select tile key), Space runs that tile's most obvious action without asking, in this order:
  **open or close a door**, **talk to a neighbouring NPC**, **pick up a pile**, **use stairs**, **loot a vehicle cargo part**,
  **butcher a corpse**, **vault a climbable obstacle**, **examine**, then **smash**. The rest of the
  tile's actions stay in one menu, which appears only for a genuine tie or a destructive choice, so
  Space never auto-smashes. Vaulting a lone climbable obstacle such as a half-height sandbag runs at
  once; the aim names the target. With no tile selected, Space acts on the tile you last pressed
  toward, and falls back to the nearby list ("Interact with what?") only before you have moved.
  **Shift+Space** toggles the selected vehicle curtain, or names nearby curtains when nothing is
  selected. Clicking your own stairs uses them, and a loaded vehicle trunk opens pickup directly.
- **`f` — attack what is aimed.** With a reticle, a hostile is attacked first: a melee swing when
  it is within the weapon's reach, otherwise the normal aiming screen for a gun. With no creature,
  a bashable aimed object is smashed and a reachable corpse that can still get up is pulped.
  With a loaded gun, any selected corpse opens **Attack the selected tile**: **Fire** is always
  offered, and **Pulp** is added only when the corpse is reachable and can still get up. Empty
  ground opens normal gun aiming; a melee weapon reports that there is nothing to attack.
  Rejections and canceled choices spend no time. With no reticle,
  a hostile in reach is attacked first (a firearm in a firing mode only at arm's length), never
  replaced by a smash; otherwise a gun opens normal aiming before the fallback of smashing the
  object you last pressed against. **`F`** forces a melee attack even while a gun is in a firing
  mode; the fire mode itself is in **Enter → Combat**. Smashing and pulping keep their normal
  moves and can ruin a brittle weapon.
- **NPC dialogue** numbers its replies in Modern: `1`–`9` and `0` pick a reply, `W`/`S` (or the
  arrows) move the highlight and Enter or Space confirms; beyond ten replies the rest use letters.
  Escape says goodbye when a goodbye without consequences is on offer. Classic keeps lettered
  replies.
- **Tab** pulls the view toward a hostile that is past the edge of the screen. **Look** and the
  **overmap** zoom with the mouse wheel; the overmap also pans by dragging with either mouse
  button, also with the cursor hidden. A drag that starts on the legend does nothing. Hovering fog of war shows the terrain you remember there.
- **Shift+WASD/QEZC — select a tile.** The eight **Select tile** actions move the selection marker
  one tile per press, starting at your position and accumulating, so Shift+direction looks around
  without entering Look mode. Wear, apply, eat, drop-adjacent, chat and save have no key of their
  own in Modern: use the inventory, Space and the Enter menu (Save and Quit is in its top list). The Mouse View
  box describes the selected tile. Selecting spends no time.
- **Ctrl+direction — peek.** Ctrl+WASD/QEZC physically peeks from the neighboring tile through
  the normal peek action. It costs the usual **200 moves**, unlike selecting; canceling returns you
  to your starting position, and the current selection is kept.
- **Shift+X — movement mode.** Opens the stance menu: `r` run, `W` walk, `c` crouch, `p` prone, and
  Shift+X again cycles to the next mode. Each change costs what the stance itself costs. F2/F3/F4 are unbound on the map.
- **Tab / Shift+Tab — targets.** Cycle forward/backward through visible hostiles, ordered by
  distance then position, wrapping at either end. Selection takes no time; **`f`** attacks the
  selected target, using the normal aiming screen with a gun. **`F`** forces a melee attack; the
  fire mode is in **Enter → Combat**.

**Ctrl+X** opens wait/rest; **`x`** or numpad 5 waits one turn. In a Modern terminal build,
**Ctrl+C** and **Ctrl+Z** are game chords (diagonal peeks), not terminal quit/suspend signals.
**Classic** retains upstream controls and normal terminal signal behavior.

**Arrow keys aim**, as in The Pit (Options → Interface → Arrow keys aim; on in Modern, off in
Classic). An arrow key puts a targeting reticle on the nearest hostile you can see, or on your own
tile, and further arrow keys move it over tiles you can see. This takes no time. The reticle tile is
highlighted and the Mouse View box says what is there. `f` then acts on what the reticle covers: a
hostile first (a melee swing when it is within the weapon's reach, otherwise the normal aiming
screen for a gun), then a bashable object is smashed or a reachable corpse that can still get up
is pulped. With a loaded gun, any selected corpse opens **Attack the selected tile**, offering
**Fire** and adding **Pulp** only if the corpse is reachable and can still get up. Empty aimed
ground opens normal gun aiming directly; a melee weapon reports that there is nothing to attack.
A hostile on the tile always takes priority over smashing it. Canceled choices and rejections
spend no time. An unreachable hostile is rejected without spending
time. Esc, walking or any action that takes time removes the reticle; Esc does not open the main
menu while a reticle is up.
Turn the option off to walk with the arrow keys again.

In **Modern**, lowercase WASD also navigates menus. Menu actions that used those letters move to
Shift+WASD, including sorting, adding rules and dropping. Context-local shortcuts remain local:
for example, inventory and pickup offer Wield and Wear alongside the map's `v` use key.
Generated shortcuts and inventory, mutation and bionic letters leave navigation keys
free. Text fields still accept normal typing; **Classic** retains the upstream controls.

In ordinary Modern menus, **Space** confirms the highlighted choice just like Enter; it never
means an unconditional Yes. A list menu that already binds Space to another action keeps that
action, including a player rebind. Spaces stay literal in filters, world names and the Lua console.
Terminal text fields preserve repeated letters, digits and punctuation even when several
characters are queued together. Gameplay input still suppresses queued repeats.
The title menu supports mouse hover and clicking; Quit asks for confirmation.

Where a Shift shortcut was already occupied, the other menu action moves:

| Menu             | Action                        | Key             |
| ---------------- | ----------------------------- | --------------- |
| Item actions     | Disassemble                   | `B`             |
| Item actions     | Hitchhiker's Guide            | `J`             |
| Armor layers     | Sort layers                   | `O`             |
| Bionics          | Toggle safe fuel              | `F`             |
| Vehicle controls | Atomic lights / doors / scoop | `B` / `U` / `R` |

![Modern control scheme](docs/fork/images/controls-modern.svg)

[The controls guide](docs/fork/controls.md) adds the Shift and Ctrl layers and a table for every
screen. Regenerate the keyboards and tables from the binding files with
`python3 build-scripts/gen_controls_guide.py`; `--check` reports stale output.
The keyboards use standard ANSI key widths; keys are coloured by action family, and the
generator reports keys bound to two map actions.

`n` **auto-explores**: each press walks you to the nearest spot you can reach that borders ground
you have not seen yet, on your current floor. It goes around walls, closed doors, known traps and
dangerous fields rather than through them, so open a door yourself to explore past it. It does not
head for a spot where someone is standing. It refuses to start while a hostile is in view, it stops like any other auto-travel (danger, or any keypress), and
when nothing unexplored is left nearby it says "Nothing left to explore nearby." If a closed door is
what blocks it, the message gives the door's direction. The classic scheme gives it no key; bind one
yourself, or pick it from the Enter action menu, which lists every action.

**Smart safe mode** (Options → Interface, on by default): safe mode, the "spotted" interruption and
auto-explore ignore a hostile that cannot get to you soon: one that is fleeing, one that cannot move
and is not next to you, or one with no route to you within twice the safe-mode distance (a zombie
behind a fence or in a sealed room; a door it can open or smash counts as open). A monster with a
ranged or leaping attack, such as a turret or a spitter, always counts, and so does anything next
to you. While you craft, read or wait, a noise from such a monster, or from one that is not
hostile, does not stop you to ask "Heard …!". Each noise remembers the monster that made it, so this
still holds after the monster walks on or leaves the area.

In the Modern control scheme, only the first blocked step prints the full "Spotted …" safe-mode
warning. Further blocked steps repeat a short `Safe mode: ! off, ' ignore` line, because the long
warning's repeat counter can wrap out of view. Classic keeps the upstream warning.

Threat checks are lazy and cached for a turn. After two failed routes, the closed-in area around you
is mapped once (up to 1,024 tiles) and later monsters outside it are ruled out without a search. A
group gets at most 12 route searches; unchecked hostiles still stop travel rather than being treated
as harmless. A large sealed horde can therefore cause an extra safe-mode stop. Changes to
passability discard the cached answers.

The welcome card also explains mouse selection, and a first tip suggests a starter goal: find water,
food and a weapon, because houses usually have all three.

<!-- dprint-ignore-start -->
<!-- BEGIN generated:keytable -->

| Key / family                                                                                                               | Action                                                                                |
| -------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------- |
| <kbd>W</kbd>, <kbd>A</kbd>, <kbd>S</kbd>, <kbd>D</kbd>                                                                     | move; bump an enemy to melee attack (the keypad moves too, and Numpad 5 waits a turn) |
| <kbd>Shift</kbd>+<kbd>A</kbd>, <kbd>Shift</kbd>+<kbd>W</kbd>, <kbd>Shift</kbd>+<kbd>S</kbd>, <kbd>Shift</kbd>+<kbd>D</kbd> | select (look at) the next tile in that direction; no time passes                      |
| <kbd>Q</kbd>, <kbd>E</kbd>, <kbd>Z</kbd>, <kbd>C</kbd>                                                                     | move diagonally                                                                       |
| <kbd>Ctrl</kbd>+<kbd>W</kbd>, <kbd>Ctrl</kbd>+<kbd>A</kbd>, <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>D</kbd>     | physical peek (normal 200-move cost)                                                  |
| <kbd>Tab</kbd>, <kbd>Shift</kbd>+<kbd>Tab</kbd>                                                                            | next / previous visible hostile                                                       |
| <kbd>Shift</kbd>+<kbd>X</kbd>                                                                                              | movement mode menu: run, walk, crouch, prone                                          |
| <kbd>F</kbd>, <kbd>Shift</kbd>+<kbd>F</kbd>, <kbd>R</kbd>, <kbd>T</kbd>                                                    | attack aimed tile / force melee / reload / throw                                      |
| <kbd>P</kbd>                                                                                                               | bionics                                                                               |
| <kbd>Space</kbd>                                                                                                           | nearby or selected-tile actions, including explicit Jump and Smash                    |
| <kbd>Shift</kbd>+<kbd>Space</kbd>                                                                                          | toggle a selected vehicle curtain, or choose one nearby                               |
| <kbd>G</kbd>, <kbd>Shift</kbd>+<kbd>G</kbd>, <kbd>Ctrl</kbd>+<kbd>G</kbd>                                                  | pick up beside you / take everything beside you / nearby list                         |
| <kbd>I</kbd>, <kbd>V</kbd>, <kbd>Shift</kbd>+<kbd>I</kbd>                                                                  | inventory / use item by kind / advanced inventory                                     |
| <kbd>F5</kbd>                                                                                                              | craft (also works with empty inventory)                                               |
| <kbd>@</kbd>, <kbd>Shift</kbd>+<kbd>P</kbd>, <kbd>Shift</kbd>+<kbd>B</kbd>                                                 | character sheet / message log / butcher                                               |
| <kbd>Enter</kbd>                                                                                                           | all action groups; Info contains character/status screens                             |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>                                                                                               | search controls, creatures, tiles and items (see below)                               |
| <kbd>1</kbd>–<kbd>6</kbd>, <kbd>Ctrl</kbd>+<kbd>T</kbd>                                                                    | hotbar slots 1-6 / assign a slot                                                      |
| <kbd>X</kbd>, <kbd>Ctrl</kbd>+<kbd>X</kbd>                                                                                 | wait one turn / wait or rest a while                                                  |
| <kbd>M</kbd>, <kbd>N</kbd>                                                                                                 | map / auto-explore                                                                    |

<!-- END generated:keytable -->
<!-- dprint-ignore-end -->

Walking into an enemy attacks it in both control schemes. Options → Interface → Attack by walking
into enemies can disable this; in Modern, select a target and press `f` for a deliberate attack.
The separate map shortcuts for Craft, Open and Jump are unbound, not removed actions:
use inventory, Space or Enter. Modern has no directional smash key: aim at a bashable tile and
press **`f`**, or pick Smash from the Space list. Classic keeps **`s`**. Walking into a closed door
still opens it. Text that names a key,
such as tutorial pop-ups and help pages, names the way to reach an unbound action instead, for
example "i → item → Activate". In Modern, the tutorial's lessons describe Modern's own way of
doing each thing (clicking, Space, selecting with the mouse), and the door lessons now appear for
the right door: the opening lesson next to a closed door, the closing lesson next to an open one.

The wait menu (**Ctrl+X** in Modern; `|` in Classic) lists 5, 30 minutes, 1, 2, 3 and 6 hours, a custom duration,
times of day and the next weather change. In Modern it also offers **Sleep** on `$`, using the
same sleep confirmation and alarm prompts as the sleep action. Classic keeps its old entries.

**Search everything** (**Ctrl+F** or **Ctrl+Space** in Modern; Classic leaves it unbound): type
any part of a name to filter a live list of the current screen's controls, with the key or menu
path that reaches each, and on the map every creature you have detected plus the terrain,
furniture, traps and items you can see or remember. Enter runs a control as if you had pressed its
key, or leaves the selection on the picked tile; Tab and Shift+Tab cycle the matches and move the
selection marker as they go. A remembered tile pans the view onto map memory instead of placing
the marker, and the tile inspector stays closed, so the list never shows what stands there now.
Nothing is listed until you type, and Escape puts the view and the marker back. The search spends
no time, never acts on the world, and never lists anything hidden by walls, darkness or a sealed
container. Inside menus the same key lists that menu's own controls, unless the menu uses the key
itself. Some desktop input methods claim Ctrl+Space; Ctrl+F always works.

**Mouse tile selection**, inspired by Sword of the Stars: The Pit, works in the terminal too.

- **Side buttons:** the back button (X1) does what Escape does where Escape cancels: it leaves
  the current screen, closes a list, answers No to a Yes/No prompt, answers No to the
  cancel-activity prompt and cancels a text prompt. It does nothing on the map, which is the
  root, and nothing on the title screen, so a stray press cannot open the quit prompt. Only the
  Modern scheme binds the button by default; Classic keeps upstream's keys and clicks. The
  binding is ordinary: the Controls screen lists it under Cancel/No as "Mouse back". The terminal
  build only sees it when ncurses was compiled with the extended mouse protocol
  (`BUTTON8_PRESSED`); the tiles build always does, and its `tests/e2e/tiles.py side_buttons`
  check is run by hand because CI's suite is curses-only.
- **Hover:** previews a tile in the Mouse View box, and the hint under it names what each button
  does. Selecting ground or an object does not stop the preview; only a locked hostile does.
- **Right click:** lists everything you can do with the tile, in a menu beside the pointer. Actions
  out of reach read "go and open the door", and "walk here" is there for open ground. On a hostile
  it locks the target without attacking, and a second right click unlocks it.
- **Left click:** does the main action of the clicked tile next to you: opens or closes a door,
  picks up items, or examines furniture, without walking. On a hostile it attacks: an adjacent
  melee swing, or the normal ranged aiming flow with a gun. Anywhere else the first click selects
  the tile and shows the path, and a second click on the same tile goes there and opens the door,
  picks up the items or examines the furniture. The path goes around fire, traps and other danger
  you can see unless the way around is much longer. With a hostile in view you take one step per
  click.
  Clicking a different tile only moves the selection.
- **Firing screen:** right click targets, the wheel cycles targets, and left click fires in Modern.
  Classic retains its upstream left-select/right-fire mapping.
- **Keyboard movement only:** turn off **Options → Interface → Click again to go** and map clicks
  never move the avatar. **Mouse movement** is the separate one-click walking option: off in Modern,
  on in Classic as upstream.
- **Safe click-to-walk**, when using a movement-enabled scheme: with Mouse tile selection and
  Safe click-to-walk on, long travel needs a second click, visible threats limit a distant click
  to one step, and a known trap/dangerous field asks for confirmation.
- **Direction prompts** ("Close where?", "Examine where?") accept a left click on a tile beside
  you or on your own tile, as Dark Days Ahead and The Last Generation do; the prompt says
  "(Direction button or click)". Classic keeps the keyboard-only prompt.
- **Popup buttons** follow the pointer in Modern: hovering a button highlights it, so Enter or
  Space confirms what is under the mouse. Clicking a button still picks it in both schemes.
- **Scrollbar dragging** (tiles): in the shared list menus (the Enter menu, item actions and
  most pickers), holding the left button on the scrollbar and moving drags its thumb, as in Dark Days Ahead; releasing selects nothing. Clicking the track or the arrows
  still jumps or steps. The terminal build has no held-button motion, so it keeps clicks only.

**Customizing.** In Modern the Escape menu starts with Options, Keybindings, Sidebar Options and the
hotbar. In Keybindings, type part of a command, or a key such as Tab to see what uses it. Up and
Down move the highlight, Enter or a second click adds a key and keeps the existing ones, and Delete
clears them. The letter-based `+`, `=` and `-` still work. Sidebar Options takes clicks: one selects
a row, a second shows or hides it or switches layout, and Space does the same. Right click a hotbar
slot in the Fusion sidebar to change it. Escape in the item picker keeps the slot as it was.

Modern list menus that used to confirm on one click now take a double click: the first click
focuses/selects the row, and the second does exactly what Enter would, including a confirmation
prompt. The two clicks must land within half a second, and tabs, filters, scrolling and other keys
reset the pairing. **Options → Interface → Modern list mouse** turns this off, so those lists act
on one click again; Classic keeps its keyboard-only lists either way, and lists that already used
two clicks keep their own pairing.
Right click keeps whatever the list already offered: its item action menu where one exists, and
otherwise its previous behaviour.
Trade's second click only marks an item; Enter or Accept still confirms the deal. Advanced-inventory
clicks do not transfer items. Armor rows stay read-only; body-part names and header arrows switch
tabs. The health report stays a scrollable text report with Close.

Inventory hover highlights an item, a left click selects it, and a double click picks it (with
Modern list mouse off, one click picks). The wheel scrolls. Right click on an inventory item opens
its actions; right click outside cancels. Pickup keeps left click as mark/unmark, and a double
click on a row picks like Enter.

**Quick pickup and pickup list.** In Modern, `g` picks up a lone item on your tile without a menu;
when several items lie there it opens the pickup picker. `G` takes everything on the tile beside you
that you face or selected (or your own tile) without a menu, and Ctrl+G opens one list of every
item on your tile and the eight around it. Drop is in the inventory. Inside the picker, `g`, Enter or Space picks up marked items, or the highlighted item
if none are marked.
Escape cancels.
Inside pickup, local shortcuts act on the highlighted item: `h` wields it and `W` wears it.
With numbered rows enabled, `1`–`9` and `0` move the highlight and `#` sets how many to take;
Classic and unnumbered lists keep typing the amount with the digits.
With the mouse, hover highlights a row, left click marks or unmarks it, a double click picks like
Enter (with Modern list mouse off, a double click only marks and unmarks), and the wheel moves
through the list. Right click lists Pick up, Wield and Wear; each acts on that item alone. The
footer shows the bound keys. When the marked items would exceed your carrying capacity, a red line
under the totals states the consequence: over weight it gives the extra mass and how much faster
stamina drains while moving (the same overburden percentage movement uses), and over volume it
notes that items that do not fit must be worn, wielded or left.
Classic keeps the upstream menu, including Enter doing nothing with no marked items.

**Options menu.** A two-row key guide keeps navigation, help and exit visible at 80×25. In Modern,
`r` resets the highlighted option to its default and `R` resets the whole page after a Yes/No
question. Hover selects a row, left click advances the value, right
click goes back one value, clicking a page tab switches to it and **[Reset to default]** at the
bottom right resets the highlighted option. Classic keeps the upstream keys; `r` and `R` have no
key there but can be bound.

When aiming: `f`/Enter fires, `x` aims one step, `u` `i` `o` pick aimed, careful or precise shots
(more care, left to right), `r` switches ammo, `F` or `m` switches fire mode. With **smarter
targeting** (Options → Interface, on by default), aiming starts on a hostile that is next to you or
already hunting you, targets behind an ally come last, and the aim panel says "Ally in the line of
fire: …" when someone friendly stands in the way.

On the overmap: `=`/`-` zoom, `R` toggles weather, `x` sets a waypoint. In the tiles version's
main view the mouse wheel zooms. Pixel minimap controls remain available through Enter rather
than a separate primary map key.

In the vehicle screen, WASD and Q E Z C move the cursor like everywhere else. The actions those
letters used to start moved to Shift: `W` crew, `A` label, `S` siphon, `D` unload, `E` rename,
`C` change tire, and `Z`/`X` zoom in and out.
Clicks select vehicle parts and overview rows or use the displayed action and tab labels. The
existing hints and mouse wheel scroll the descriptions and parts list.

**Driving dashboard** (Options → Interface → Driving dashboard, `DRIVING_DASHBOARD`; issue #21)
is off by default in both terminal and tiles builds. Turning it on expands Fusion's existing
32-column **Vehicle** card, or the floating **Vehicle** window in the legacy labels/grouped
layouts, while driving or remote-controlling. Leaving it off preserves the compact reading.
Classic and compact layouts keep their existing panels regardless of this option.
The [native capture comparison](docs/fork/visual-changes.md#driving-dashboard) shows the compact
and expanded readings on the same car.

The title row owns the speed, its unit and the compass letter; the body owns the speed bar, the
azimuth, the cruise state and target, the engine state, both tanks and the aircraft row, so no
value is printed twice. A remote-controlled vehicle adds a **Remote control** row. Vehicles with
a `WING` part add `Takeoff  55 mph no lift`; it becomes `lift` once the current speed reaches the
number, using the speed unit from Options. A wing that cannot lift the vehicle reports `no lift`
at any speed.

Every state is a word or shape as well as a colour: the cruise line says `On`/`Off` and names its
target, the engine line says `On`/`Off` and marks strain with `!`, `!!` or `!!!`, fuel and battery
rows say `low` or `empty` beside a filled bar, and the takeoff row says `lift`/`no lift`. The speed
bar fills toward the vehicle's safe speed; above it the row turns yellow and gains the `!`
marker. A
collapsed window keeps the one-line reading `<speed> <unit> <compass>`.

Fusion keeps these instruments in its existing 32-column lower-left card, using the same
glyphs, labels and palette as its other cards. Fusion is active at 140×36 or larger; at 80×25,
selecting Fusion falls back to grouped. The legacy floating window remains movable,
collapsible and hideable in Sidebar Options; its collapsed title keeps the compact summary.
**Floating HUD windows** controls that legacy window, not Fusion's card. Disabling the floating
window or losing room restores the existing fixed readout rather than covering other windows.
At 80×25 check the grouped fallback, leaving the avatar and vital readings visible.

This is a presentation option only: driving controls, configured speed units and action time
costs do not change. Remote-control and aircraft readings remain available. Bar glyphs and words
carry the meaning with colours off, in terminal and tiles builds. The dashboard adds no artwork:
it uses the existing HUD compass, fuel and battery glyphs and text, not copied or generated art.

A **Controls** strip at the bottom of the sidebar shows the most used keys. `? all keys` stays
near the movement hints, and up to three rows keep the other hints visible. It reads live keybindings,
so action hints stay correct if you rebind them. On a terminal too short for three rows the strip
keeps its first row or two instead of vanishing, so the core keys stay on screen.
The compass gives up rows first. Hidden panels do not reserve space, and sidebar spacers count
toward the available height.
While driving, the movement hints become `ws throttle` and `ad steer`. Releasing the controls
restores the walking hints. With **Menu key hints** on (Options → Interface), opening a menu
switches the Controls strip to that menu's registered keys. A one-line Controls footer is drawn
over the bottom row of the active in-game menu, including inventory, pickup, crafting, look-around,
aiming and the action menu. It is inactive on the title screen and while game data is unloaded.
Closing the menu restores map keys. Hints include Ctrl-only bindings and
follow rebinding. Hide the Controls panel to hide both displays, or turn Menu key hints off to
keep the old map-only strip. This also applies in Classic when its Controls panel is enabled;
it does not change Classic bindings.

**Follower commands**: open Chat from Enter (or interact with a nearby follower), then `P` opens the command palette. Choose a follower
when more than one is nearby. Change engagement, aiming, gun use, movement and item rules
without entering dialogue; bionic reserve and recharge appear only for followers with bionics.
Rules belong to the selected follower, and the palette can copy another follower's rules.
Options → Interface → NPC interface turns it off and keeps the original chat commands.

**Classic controls** are one option away: Options → Interface → Control scheme → Classic restores
the original vi-keys and numpad layout and makes Y/N prompts want capitals. Bump attacks default
to on in both schemes. Upgrades keep saved option choices: if an older profile has
**Attack by walking into enemies** off, enable it under Options → Interface. Your own key changes
are kept in both schemes, because the game now saves only the keys you changed. The modern layout
lives in `data/raw/control_schemes/modern.json` on top of the untouched upstream keybindings, so
other schemes can be added the same way. Quick stack, sort pile,
directional attack, auto-explore and body status have no key in classic; bind them or use the Enter action
menu. Modern groups actions under Enter, inventory and Space; right clicks list a tile's actions,
Ctrl+direction peeks, Ctrl+X waits/rests, Shift+X opens the stance menu and Shift+direction
selects a tile.

`keybindings.json` starts with a format marker and holds only the keys you changed, including a
key set back to its upstream default. A file saved by an older version, without the marker, held
every key: entries in it that only repeat upstream's default are ignored, so it cannot undo the
scheme.

Clearing the last local key leaves an action unbound in that context. Choosing **Add global**
afterward removes that empty override so the new global key works immediately and after restart.
An action with remaining local keys still requires removing them before adding a global binding.

**Contextual interact** (Options → Interface → Contextual interact, on by default in Modern):
Space acts on the tile selected by right click (or a bound Select tile key) and lists its applicable
actions, including Open, Close, Examine, Pickup, Butcher, Jump and Smash. On your own tile it also
offers Ascend and Descend, using the same mount, vehicle and rope checks as the stair keys. Without a selected tile,
Space gathers the actions of every tile around you into one list, named by direction, and
highlights the tile of the highlighted row; a single safe action runs directly. Jump and Smash
always need an explicit choice; Smash uses local `S` so `s` remains menu navigation. It never
auto-attacks. Use item actions through inventory or the general Enter menu.

**Stances**, as in Quasimorph: **Shift+X** opens the stance menu in Modern (Shift+X there cycles);
the Status box shows the current mode as a figure. F2/F3/F4 no longer select stances on the map. The
movement mode menu remains in Enter; Classic keeps its upstream movement controls.

Your first new game opens with a short welcome card listing these keys (Options → Interface →
Show welcome card brings it back). Like Caves of Qud's Classic and Roleplay modes, it then asks how
death works: _Permadeath_ (the default) or _Roleplay_, which offers to reload your last save when
you die. Autosave is on, so that save is recent. This only sets upstream's Options → General →
Prompt on character death, so you can change it later.

The first time your character gets hungry, thirsty, tired, hurt, overloaded, sees a hostile, steps
onto stairs or meets the night, a one-line tip in the message log says what to do and names the key.
The stairs tip uses the keys that are actually bound, so Modern and Classic both read correctly, and
one early tip says that the game saves for you, since new players look for a save key that does not
exist. Each tip shows once per character; Options → Interface → Show first-time tips turns them off.

With mouse tile selection, the hover hint names what a left click on that tile does, such as
"left: open the door", and that a right click lists its actions. When mouse movement is explicitly enabled,
hints name the suggested click action and its key instead.

Yes/No prompts are selectable buttons. They open on **No**: move with the arrow keys (or `y`/`n`),
press Enter or click a button to answer, and Esc always cancels. Options → Interface → Answer Yes/No
prompts with Y and N makes `y`/`n` answer at once instead; the classic control scheme turns that on.

## Look

The terminal version stays pure text. The tiles version adds effects that only make sense with
pictures, and uses the bundled default tileset (MSX++ UnDeadPeople).

- **Color theme** (Options → Graphics). The default, _Terminal_, takes your terminal's palette and
  background, so the game follows whatever theme your desktop uses (Omarchy, base16, pywal and so
  on). _Tokyo Night_, _Catppuccin_, _Gruvbox_ and _Everforest_ are built in for terminals that
  allow palette changes, and _Classic_ keeps the original colors.
- On terminals with 16 colors, bright colors get their own color pairs instead of depending on
  bold text being drawn bright, which most modern terminals no longer do. Light and dark variants
  stay distinct and text no longer turns bold at random.
- Readable map glyphs (Options → Graphics): trees are ♣, pines ♠ and saplings τ instead of the digits
  7, 4 and 1 that newcomers read as numbers.
- Rounded window corners in the terminal version (Options → Graphics → Rounded window corners).
  Borders are drawn as real Unicode in UTF-8 terminals, which many terminals render better than the
  old line-drawing character set. Map walls keep square corners.
- Quieter main menu and a clearer pick-up list. When no character templates are saved,
  the Preset Character hint points to Custom Character instead of suggesting a saved preset exists.
  Existing menu actions and hotkeys are unchanged.
- **Status effect animations** (tiles view only). Every creature in sight — you, NPCs, monsters —
  carries a small looping overlay for a state it is in: a blood drip that falls down while it
  bleeds, flames while it burns, a poison icon while it is poisoned or sick, the dizzy stars and
  spiral while it is stunned or dazed, a bobbing "zz" while it sleeps, and a snowflake while it
  is cold. Monsters never got these; the overlays are the ones the tileset already draws on
  characters. They loop in real time even while you stand still, starting without another keypress.
  Options → Graphics → Status effect animations turns them off.
- **Fading sound markers**: the `?` for a sound you heard but cannot see stays for a few turns,
  dims, and becomes a small `·` once it is two turns old in both the terminal and tiles views, so
  a fresh cue looks different from a stale one; a cue on another level keeps its `^` or `v`
  arrow. The Mouse View line for that tile names where the sound came from — here, above or
  below — and how old it is (`Heard a yell from above, ~2 turns ago.`). Markers age out while a
  multi-turn activity spends turns, not only after a player action, so no cue outstays
  Sound marker turns. The first marker in a game explains the glyphs in the log once, when
  Options → Interface → Show first-time tips is on. Losing your hearing clears the markers
  already on the map. Options → Interface → Sound marker turns sets how long a cue lasts (1
  turn gives the upstream behaviour, where it vanishes after your next action); Sound markers
  shrink off keeps the `?` or arrow for the marker's whole lifetime, and the colour still fades.
  Pause when sound markers age is off by default. Turn it on to hold up to four changed marker
  frames per activity for about 250 ms each; the pauses do not spend in-game time.
- **Activity line in the log**: while an activity runs, the top row of the Message log names it,
  its progress and the time left, counted with that activity's own speed factors. Further log
  rows keep their messages. Options → Interface → Activity line in the log turns the line off
  and gives the row back to messages.
- **Monster health bars** (tiles view): a small bar under every hurt monster in view, using the same
  coarse reading the look-around list gives rather than exact hit points. Options → Graphics →
  Monster health bars turns it off.
- **Enemy edge arrows**: when a hostile you can see is outside the map window — the view is offset
  or zoomed, or it is simply past the edge — an arrow at the edge of the view points at it, red when
  it can reach you soon and yellow when it cannot. The arrow sits on the edge itself when the
  hostile is hunting you, one cell in when it is only trailing. Only hostiles you can already see
  get an arrow, so it shows nothing new about the world, only where to look. Options → Interface →
  Enemy edge arrows turns it off.
- **Cursor panning**, off by default: hold the mouse at the map edge to pan during normal play.
  Hover and clicks follow the panned view. Returning to the middle or moving into the sidebar
  stops scrolling; pressing a key recenters the view without making hover consume a turn.
  Options → Interface → Cursor panning enables it; Edge scrolling chooses the speed or disables it.
- **Container highlight** (Options → Interface): the container the pointer selects is tinted.
  Yellow means its contents are visible now; cyan means you have seen items inside it before and
  its contents are hidden now. A container whose contents you have never seen stays untinted, so
  hidden loot is never revealed. The memory records only loot you actually observed: looking
  inside an empty container clears it, so an emptied container gets no tint later. The terminal
  recolors the container glyph; the tiles version tints the selection highlight.
- **Pixel minimap zoom** (tiles): choose 1x, 2x or 4x under Options → Graphics without changing
  the main map's zoom. **Pixel minimap item markers**, off by default, adds gold dots for loot you
  can currently see. Items behind walls or inside sealed furniture do not get markers.
- **Item layering on furniture** (tiles): items sit slightly above tables and other furniture,
  using the same item, corpse and variant sprites as the map. Turn it off under Options → Graphics
  to restore the original sprite height.
- **Cliff edge shading** (orthographic tiles): a narrow dark edge marks a visible drop into open
  air without covering the ground texture. Hidden openings are not revealed. Options → Graphics →
  Cliff edge shading restores the original view.
- **Lock icons on doors you found locked** (tiles, on in Modern): a small lock icon marks every
  door you personally found locked, including remembered doors outside your sight. It never marks
  a door you have not tried. Options → Graphics → Lock icons on doors you found locked turns it off.
- **Item thumbnails in UI** (tiles): inventory, the wield/wear/read/eat pickers, the pickup menu and
  the other item lists that share their row layout show the item's real sprite, including jewelry
  variants and corpses. Filtering clears old thumbnails, and sprites stay inside their list window.
  Options → Graphics → Item thumbnails in UI turns them off.
- **Mood lighting** (tiles): atomic lamps cast green light, blue glowsticks cast blue light, and
  candles and fuel lanterns cast warm light. Other colored emitters use the same native lighting
  path. Brightness, range, fuel use and game rules are unchanged. Options → Graphics → Colored
  lighting turns the tints off.
- **Fuller default tileset**: 12 sprites the bundled tileset lacked (atlatl, sewing machine,
  concrete ramps, treetops and others) come from the CDDA tilesets (CC-BY-SA 3.0, credits in
  `gfx/MSX++UnDeadPeopleEdition/fork_fill_CREDITS.md`).
- **More item pictures in the terminal**: 132 ASCII pictures from CDDA (CC-BY-SA 3.0) for 134
  items such as ammo, jars, bags and batteries, at the end of the item description like upstream's
  own (Options → Graphics → Enable ASCII art in item descriptions).
- **Window scaling** uses the selected monitor's usable desktop bounds. A supported 2× window
  no longer shrinks to the minimum size during startup.
- **Overhaul soundpack**, the default when the Otopack is not installed: footsteps, melee swings
  and hits, bullet impacts, reloads, bites, bionic zaps, menus and vehicle doors from Kenney's CC0
  packs. It has no music: gunshots, deaths and ambience stay silent rather than use a sound that
  does not fit. Sources in `data/sound/Overhaul/CREDITS.md`. Music and ambience come from the
  Otopack, which upstream release builds include. A source checkout downloads it separately:
  `bin/install-bno.sh` uses `build-scripts/bundle-registry-mods.ts` and keeps the pack's
  credits with its files. Pick it under Options → General → Choose soundpack.
  With shoes on, footsteps follow the ground type; moving through obstacles has its own clearing sound.
- **A 24-voice budget for one-shot world sounds.** The mixer never plays more than 24 one-shot
  effects at once, so a large crowd cannot turn into a wall of overlapping clips. At the limit a
  new cue takes the place of the lowest-priority voice, then the quietest one, then the oldest, so
  no cue is refused while a track is free. Music and the looping ambience beds have their own
  reserved channels and are neither counted nor evicted. A creature's idle sound is the first
  voice to give way, and its map marker is drawn only when the cue actually played.

- **Floating HUD windows**, from the Opus HUD proposal's slide-2 mockup: in the labels,
  labels-narrow and grouped layouts the readings are ten titled windows over the map — Weather,
  Combat, Needs, Limbs, Stats, Movement, Weight, Compass, Log and Vehicle. A title row carries the
  window name, one line of live state and `[-]`. Clicking the name or the control collapses and
  restores the window; dragging the rest of the title moves it. Clicking, dragging or pressing
  **Enter** on a window in Sidebar Options brings it to the front. Windows stay inside the map and
  never cover the sidebar. A window that cannot fit, or that is turned off in Sidebar Options,
  hands its reading back to the sidebar. Positions, stacking order, collapse and visibility save
  per character. The Vehicle window appears only aboard or while remote-controlling.
  Both the terminal and tiles builds draw the windows.
- **Fusion HUD** is the layout new configurations start with, on screens of at least 140×36
  cells; smaller screens draw grouped instead. A one-line ribbon (date and time, weather, light,
  wind, safe mode) runs along the top left, one key bar runs along the bottom of the map, and the
  right sidebar stacks **STATUS** (the original limb bars in two rows of three — `L ARM`, `HEAD`,
  `R ARM` over `L LEG`, `TORSO`, `R LEG` — then Stamina, then one line naming only the needs that
  need action, each wound with the limb that carries it in the wound's colour (`Pain 1  Bleeding
  L ARM`) and each heavily encumbered part as `Encumbered TORSO` in the character sheet's own
  encumbrance colour, worst part first and a third folded into `+N`; clicking the encumbrance
  entries opens the armor layers screen, and nothing wrong reads `✓ Needs met` with focus and
  mood), **AROUND** (each creature in sight by name, direction and distance, hostiles first),
  **LOADOUT** (the held weapon with its ammo and six numbered hotbar cells), **MAP** (the pixel
  minimap: turn _Pixel minimap_ off to clear it, and it gives way when the column is full) and
  **LOG** (messages in the log's own colours); the log takes every row the sections above leave.
  The map keeps only the ribbon row, the key bar and the VEHICLE card, and the character stays
  centred. Select fusion, grouped or another layout in **Enter → Misc → Sidebar Options**.
- **Fusion key bar.** A centred row of the keys the moment needs: `move`, `interact`, `inventory`,
  `menus` and `all keys` normally; `fire`/`attack`, `reload`, `next target`, `run` and `all keys`
  while a hostile is in sight. Every key is the player's live binding, and an unbound one is left
  out. It shares the bottom row of the map with nothing: the VEHICLE card sits one row above it.
- **Hotbar** (Modern, fusion LOADOUT section): six quick slots on `1`–`6`. **Ctrl+T** opens _Assign
  a hotbar slot_: pick a slot, then an item (Esc clears it). A slot remembers the item type, not the
  stack; its key does what the Use menu does with the first matching carried item (read, eat, wield,
  wear or activate; a wielded gun is reloaded). An empty slot, or one whose item you no longer carry,
  only says so. Slots are saved with the character, so they work in every layout; only the fusion
  LOADOUT section draws them, and clicking a cell uses it. A slot with nothing assigned uses the item
  whose inventory letter is that digit. Classic has no default hotbar keys; bind _Hotbar slot N_ if
  you want them. Aboard or remote-controlling a vehicle, a **VEHICLE** card (azimuth, speed, cruise,
  engine, fuel, battery) sits at the bottom left of the map, one row above the key bar.
- **Inventory item menu** numbers its rows `1`–`9`, `0` in Modern; the old letters still work.
- **Grouped right sidebar**, based on the Opus HUD proposal: its HUD groups are the windows above,
  so the sidebar keeps Location, Controls and the optional Map. The Location group keeps its 5×5
  overmap chunk; the larger pixel minimap remains an optional **Map** panel in Sidebar Options.
  Below 40 rows, any remaining groups lose their borders and titles.
  Existing saved layouts stay unchanged. Select **grouped** (or
  labels / labels-narrow) in **Enter → Misc → Sidebar Options**. **Options → Interface → Floating
  HUD windows** turns the windows off; Classic and compact layouts always keep their combined
  panels. **Options → Interface → Sidebar position** keeps the sidebar right or left, and the
  windows clamp to the remaining map. The weather, status and vehicle box options seed each
  window's first corner and visibility. **Compact corner bars** restores the old one-row bars and
  does not apply while the floating windows are active. **Box icons** selects their icon style.
- **Optional Weather and Status map boxes** remain available when the floating layout is off
  (labels, labels-narrow, grouped) and in the Classic and compact layouts.
  Weather has four rows: an icon and description, season/day with time and a short sky track,
  Light, and Wind. The sky track shows the sun crossing the day, or at night the moon in its
  current phase crossing the night, so the night's moonlight can be judged at a glance; it is
  hidden underground. The box widens to fit its widest row, so a long weather name, a
  temperature or a translated date is never cut off.
  A watch reveals exact time; without one, time is approximate above ground and unknown below.
  A thermometer adds outdoor temperature. Wind letters name its origin; arrows show its flow.
  Status shows weapon and ammo, stance, and the fighting style once one is chosen. Below them
  it lists only the needs that call for attention (**Pain, Thirst, Hunger, Rest, Body temp**), one
  row each, or a single **Needs met** row when all are fine. Only a very hot or very cold body
  presses the Body temp row: mild warmth and chill stay in the detailed panels. Relevant mana
  remains `current/max`. Heat and cold each carry their own row icon; Rest uses one glyph.
  In the graphical version the floating Stats, Movement, Weight and Limbs windows use the
  same bundled icon set for Str, Dex, Int, Per, Power, Safe, Speed, Sound, Stam, Mood,
  Focus, carried weight, carried volume, and the bleeding, infected, bitten, bandaged,
  disinfected and broken limb states. Terminal Nerd Font, Unicode and Text only rows are
  unchanged and carry no bundled glyphs.
  With icons the rows carry no labels; **Text only** keeps a label on every row. Normal gameplay
  descriptors and colors remain intact; Body temp describes body comfort, not the outdoor
  temperature.
  Options → Interface → Weather box / Status box moves or disables each box. Box icons selects
  **Text only**, Unicode or **Icon font**. The graphical version bundles the icon font: Material
  Design Icons, human stance figures for walking, running, crouching and lying prone (Pinhead,
  CC0), and the approved stat, movement, weight, needs, limb and vehicle glyphs, and uses it by
  default. A terminal needs a [Nerd Font](https://www.nerdfonts.com/) for
  it. Boxes avoid each other and the avatar's map center. A cramped Status box falls back to
  loadout-only or the sidebar; Needs disappear from the sidebar only when the box can carry them
  in Status. Weather, weapon and mana sidebar fields likewise return when their box cannot
  fit or is disabled, including immediately after changing options or resizing.
  **Compact corner bars** (Options → Interface) draws Weather and Status as one-row strips
  instead of the larger boxes when the floating windows are off. The Weather strip holds the same
  readings on one line.
  The Status strip holds weapon, chosen style, stance and mana, with urgent needs when they fit.
  The sidebar keeps the panels that the full boxes hide, so a short strip loses no reading.
- **Readable default typeface:** bundled JetBrains Mono NL Regular with Unifont fallback,
  anti-aliased at size 18, with 11 × 24 UI cells and square 24 × 24 map/overmap text cells.
  Oversized TTF glyphs shrink to fit their cells instead of losing strokes, including fallback
  symbols. Existing custom font files remain supported. Graphics options control cell dimensions,
  size and blending. [Font credits and licenses](docs/fork/asset-credits.md#fonts).
- **Vehicle box** appears when you board a vehicle or control one remotely. It shows
  azimuth (degrees clockwise from north), current speed, cruise target, engine state, the selected
  engine's fuel percentage and battery charge. Aircraft keep their takeoff-speed readout. Low fuel
  and battery readings change color; empty fuel still reads `0%`. With the floating layout on it
  is the bottom-right window (the `HUD_VEHICLE_BOX` option seeds the corner and visibility); when
  the layout is off or a fixed layout is selected it is the old map box or sidebar panel. The
  Vehicle sidebar panel steps aside only when the window/box fits; disabling it or losing room
  restores that panel. The optional **Driving dashboard** expands Fusion's Vehicle card and the
  legacy floating window; with it off, this compact reading remains available.
  In the graphical version the vehicle rows use bundled speedometer, cruise, engine on/off
  and takeoff glyphs in both the vehicle window and the driving dashboard. Terminal and
  other modes keep the original indent.
  Speed, azimuth and fuel values stay readable at the minimum supported 80 × 25 terminal size.
- **Smooth vehicle rotation** (Options → Graphics, tiles only): a vehicle that faces a direction
  other than north, south, east or west is drawn as one rotated vehicle. Each of its parts is
  turned by the exact heading and grown just enough to reach the next part, so the staircase of
  axis-aligned sprites disappears. Tilesets that draw their own directional sprites keep them,
  and isometric tilesets are unchanged. Turn it off to get the old axis-aligned drawing.
- **Body panel** (inspired by Project Zomboid's health screen): the sidebar lists every hurt limb
  and what is wrong with it (bleeding, infected, bitten, broken, bandaged, disinfected).
  In the graphical version bundled icon glyphs mark the bleeding, infected, bitten,
  bandaged, disinfected and broken limb states in the sidebar and full view.
  **`h`** in Modern, or **Enter → Info → Body status**, opens the full view with every limb's health and what to do
  about wounds. Hide it like any panel from the sidebar options. The Hitchhiker's Guide remains
  available through Enter and item context menus.
- **Aligned sidebar**: every row uses one label width and one column grid, with a space after each
  colon, in every sidebar layout. The separate Sound panel starts hidden, because the Movement row
  already shows the sound level; turn it back on from the sidebar options.
- Gun and ammo info show **loudness**: the noise of one shot and a word for it (quiet, loud, very
  loud, deafening). An unloaded gun shows its default ammo, like the other stats.

## Sound & volume

Open **Enter → Misc → Sound & volume** to toggle **Sound**, **Music**, **Music follows the game
state** and **Monster ambience**, or adjust music, sound effect, ambient and monster ambience volumes.
Music starts on; it needs a soundpack with music. Music, sound effect, ambient and monster ambience volumes start at 50 (a saved value is kept). **Monster ambience** starts off: it plays the idle
sound a monster's data names, on its own 8–20 second pace per creature. No shipped monster declares
one and no shipped soundpack has the audio, so a mod must add both. On sound builds, a missing clip
or zero volume leaves no cue or marker. Idle sounds never wake a sleeper or interrupt an activity;
a crowd is held to four new cue clips per quarter second. Up/Down selects a row, Left/Right changes
it, and Enter toggles a switch or raises a volume. Changes apply immediately; **Escape** closes the
menu and saves them. The terminal build instead shows “Sound is unavailable in this build.”

Overhaul ballistic gunfire maps 36 weapon ids: a near `fire_gun` sound and a distant
`fire_gun_distant` sound. Suppressed gunfire has no separate distant event; the nearby
suppressed variant randomly uses the suppressed pair. Energy weapons remain silent by default.

**Music follows the game state** (on by default) selects a soundpack's `danger`, `vehicle`,
`underground`, `night`, `shelter` or `explore` playlist, in that priority. A missing, empty or
unplayable context playlist falls back to `title`, which remains required for the main menu and
single-playlist mode. That resolved playlist is observable as `gapi.music_playlist()`, which reads
the context id, or `title` when the pack has no playlist for it.
Danger starts at once; sleep releases it at once. Other changes wait for the
new context to remain the best choice for 4 seconds and the current context to have been active for
20 seconds. Danger clears after 5 seconds without a hostile and at least 20 seconds of play. Changes
crossfade over 2 seconds; while the `danger` playlist plays, older danger ambience themes stay quiet.
Turn the row off to play the `title` playlist everywhere.

## Items and storage

Upstream expects you to set up loot zones and run a sorting activity to keep a base usable. Here
that is optional:

- **Quick stack (Enter action menu)**, as in Terraria and Hytale. Everything you carry goes into storage within reach (a walkable straight line, dark or not)
  nearby (shelves, lockers, counters, vehicle cargo) that already holds the same item, or mostly
  the same kind of item. Loose piles on the ground are left alone. Worn, wielded and favorited (`*` in the
  inventory) items always stay with you. It costs the time it takes to walk over and put things
  down.
- **Sort pile (Enter action menu)**. Dump a haul in one place, stand on it and choose Sort pile. Each item goes to the
  nearby storage that already holds the same thing or mostly the same category, or to a loose pile
  of exactly the same item. Put one example of
  each kind of thing where you want it to live, and everything else follows.
- **Bigger crafting reach.** Crafting and construction pull from items within 12 tiles (upstream:
  6), so a workshop with stocked shelves works like a Hytale workbench next to chests. You can
  change it under Options → Debug → Crafting range.

- **Advanced inventory (Enter action menu) opens like a loot window**: everything around you on
  the left, your inventory on the right. Upstream's default pointed at the empty tile below you.
- **Crafting (`i`, then F5) opens on something useful**: recent recipes, or the first category
  you can craft from, not an empty favorites list. **Construction (Enter action menu)** does the
  same: an empty Favorite tab opens on `All` instead.
- **One pick-up list**: `g` shows everything within reach in one list.
- **Unpacking is a take list.** Activating a first aid kit, go-bag, survival kit or alien pod opens
  one list with every content marked. Enter takes them; a click or Right unmarks one row; digits
  typed before a click take that many charges; `W` wears the highlighted item; Escape leaves
  everything on the floor. The row shows how many charges of a stack it will take. Taking costs
  the same 100 moves as picking the item up by hand, and a selected item that will not fit stays
  behind with a message saying you cannot carry it. Wearing into a filled slot offers
  **Replace it**, **Layer it** when layering is legal, or **Cancel**; layering shows the added
  weight and encumbrance.
  Options → Interface → Unpack into a take list turns the list off and drops every content at once,
  as upstream does.
- **Wear preview.** The Wear menu's CHANGE column names the body part that would gain the most
  encumbrance, and a three-line block above the footer shows every changed part before the item is
  put on: `Torso 12 → 37 (layering +10 with hoodie) · melee hit -37%, dodge -3`, followed by
  warmth, storage and time. The parenthetical names the worn item on the same layer; the numbers
  come from the character sheet's own encumbrance formulas, so the sheet and the preview agree.
  An item that adds nothing says `No encumbrance change`. The item menu's description shows the
  same lines, and the unpack take list uses the same numbers for its layer prompt.
- **Combine** (item menu, `C` in the modern scheme): partly used tools that hold their own charges
  and that nothing refills, such as matchbooks, pour into one, as in Project Zomboid. Every charge
  is kept and the emptied copies go away. Duct tape, thread and other counted items already stack.
- The crafting menu's full-description search (`d:`) remembers each recipe's description for the
  turn, so refining a search no longer rebuilds every item (from CDDA #77914).
- **Crafting part preview**: the panel starts with missing materials. `[parts:make]` marks a
  missing component with a known producer that can make one batch now; `[parts:known]` marks a
  known producer blocked by its materials, tools or qualities. `p` in the modern scheme opens the
  producer recipe. The selected recipe shows the missing units, producer prerequisites and native
  time estimate; charged outputs and byproducts count towards the units. Above 50 producer batches,
  it shows the batch count and time and prerequisites per batch instead of a misleading total.
  This is an immediate-producer preview, not a recursive plan or a promise that the inventory can
  supply every batch. Options → Interface → Crafting part chains restores the original panel.

- **Fewer battery types.** The light-minus, high-capacity and disposable variants are folded into
  three cells: light (150 charge), medium (750) and heavy (1500). Atomic cells stay as the rare
  long-life option, along with car and storage batteries. That is 9 batteries instead of 19, and
  every device takes the one cell size that fits it. Old saves convert automatically.
- **No duplicate containers.** The plastic 30-gallon barrel, steel keg, medium cardboard box, bag in
  a box and squeeze tube were near-copies of other containers and are merged into them.

- **Black powder handloads stack with factory rounds.** The 75 `bp_*` ammo items are gone. A
  black powder round is the normal round with a _black powder_ stack modifier, so 30 factory 9mm
  and 10 handloads make one stack, shown as `9mm JHP (40, 10 black powder)`. Each shot rolls which
  round fires, and only black powder shots hit softer, spread wider and kick less. They also keep
  their handload misfire chance, black powder fouling and muzzle smoke, and cost half as much as
  factory rounds. Loading, unloading and splitting keep the right share of handloads. Both mixed
  and pure handload stacks disassemble using the base round's recipe and return plain components,
  including smokeless powder where that recipe supplies it. The handloading recipes are still
  there, listed as `9mm JHP (black powder)`.
  Rounds already defined as black powder, such as the .45-70 handload, keep their own ballistics
  without an extra modifier; applying both would reduce their damage twice.

- **Jewelry: 292 items down to 9.** Rings, bracelets, earrings, necklaces, lockets, hairpins,
  tiaras, cufflinks and dental grills are one item each. The metal and gem are a variant the piece
  remembers, so you still find a "ruby and gold ring" or a "copper bracelet". Each one keeps its
  own price, material and melt-down parts (the ruby and the gold). Loot tables still name the exact
  piece they used to, and old saves convert. Pieces with a use or a story of their own stay
  separate: watches, badges, medals, holy symbols, wedding, engagement, purity and signet rings.
- **Books, games and belts.** The same treatment applies to 30 novels and other light reading,
  which become one _paperback_ ("western novel", "Murdered by the Grapevine", "book of poetry").
  Eight board and tabletop games become two items, and seven judo belts become one. Professions
  still start with the exact piece (the black belt, the gold necklace).
- **Jewelry stacks.** Different rings share one stack, like items in Don't Starve: "3 rings".
  Each ring still keeps its own name, gem, metal and price, so a stack is worth what its pieces
  are worth. With a tileset, each piece shows the sprite of the item it used to be.
- **Food of any freshness stacks**, with its rot averaged, as in Don't Starve. Rotten food never joins
  fresh food. Options → General → Freshness similarity threshold brings back the stricter
  upstream rule (0.25).
- **One MRE.** The 26 MRE boxes are one _MRE_. The entree is a variant
  (`MRE - Chili & Beans`), and opening it still gives that entree.

Zones (`Y`) and the loot-sorting activity are still there for anyone who wants them; loot sorting
just has no key in the modern scheme.

## Firearms

The guns and calibers CDDA cut over the years (5.45x39, 5.7x28, 4.6x30, 7.62x25, 9x18, .454,
.460, .500 S&W, .38 Super, .270 Win and .700 NX, with the AK-74M, AN-94, FN P90, Five-seveN, MP7,
PPSh-41, Tokarev, Makarov, S&W 500, Raging Bull and friends) live in Bright Nights' _Exotic ammo
types_ mod. It is now on by default for new worlds, so they spawn in normal loot. Leave it off
when creating a world if you prefer fewer calibers.

## Optional mods

**Limited Zombie Revival** (by sagittarius72, MIT) is bundled and can be picked when creating a world.
Zombies still rise, but weakened according to how mangled the corpse was, helpless for a moment
after rising, and only a limited number of times. It's a middle ground between upstream revival and
switching it off.

**Stocked River Barges** is a fork mod that new worlds enable by default; untick it under World
Mods to keep upstream's barges. Upstream thinned river barges ("cargo ships") to about one crate
per 52 tiles. The mod restores full holds with the same crate types, stocks the crew quarters'
trash cans, counters and sinks, and adds a few of the sealed Hermex containers the deck graffiti
warns about (military, rare or science loot). Sunken cargo ships were already full and are
unchanged.

## World presets

World creation offers ready-made settings for players who do not want to tune each world option.
On the World Options tab, or on the Current world page of the in-game options, press **p**
(modern scheme) and pick a preset. A preset first resets the page to the defaults and then sets a
few existing options; every value stays visible and editable afterwards:

- **Relaxed**: more loot and usable vehicles, fewer and weaker monsters that evolve more slowly,
  fewer NPCs.
- **Scarce**: 0.8x loot, 0.65x guns and ammo, fewer and more damaged vehicles. These are the
  values players on the r/cataclysmbn difficulty thread recommend.
- **Hardcore**: half the loot, more and tougher monsters that evolve faster, more NPCs, rare and
  wrecked vehicles, wandering hordes, crowd crush and a start surrounded by zombies (Black Road).
- **Default (reset page)**: the plain defaults.

Experience speed and skill rust are global Debug options, not world options, so presets do not
change them. Mods can add presets with the `WORLD_PRESET` JSON type
(`docs/en/mod/json/options.md`). The classic scheme has no preset key.

## Plumbing (fluid grids)

Upstream's fluid grid connects tanks, sinks, showers and pumps inside one overmap tile. The fork
keeps its rules and makes failures explain themselves:

- The plumbing kit says why a connection cannot be made (another overmap, already connected, not
  connected) and only uses up parts and tools when the connection succeeds.
- Its report lists each stored liquid with the grid's total and capacity.
- Pouring or filling more than the grid holds says how much went in; the rest stays in your
  container.
- A tank that cannot be disconnected says whether the rest of the grid lacks room or cannot hold
  that liquid, and what to do.
- Mixing clean and tainted water in a single-tank grid explains that one tank holds only one kind.
- Disconnecting a tank no longer deletes items lying on its tile, and splitting a grid keeps every
  milliliter.

## Stack modifiers (for modders)

Variants that differ only by a uniform tweak do not need their own item type. Define the tweak
once and let stacks count how many of their units carry it:

```json
{
  "type": "stack_modifier",
  "id": "black_powder",
  "name": { "str": "black powder" },
  "damage": 0.8,
  "armor_penetration": 0.5,
  "dispersion": 1.2,
  "recoil": 0.76,
  "price": 0.5,
  "price_postapoc": 0.5,
  "ammo_effects": ["RECYCLED", "BLACKPOWDER", "MUZZLE_SMOKE"],
  "remove_ammo_effects": ["NEVER_MISFIRES"]
}
```

- A recipe marks its output with `"result_stack_modifier": "black_powder"`.
- A `MIGRATION` with `"stack_modifier": "black_powder"` turns an old item id into the base item
  with every unit modified, so saves keep their handloads.
- Stacks merge regardless of modifiers; counts add up on merge and split proportionally, with
  random rounding of fractional shares. Disassembly consumes the same proportional share and
  returns the base recipe's plain components; modifiers do not block disassembly.
- `damage`, `armor_penetration`, `dispersion` and `recoil` are multipliers, defaulting to `1`.
  They apply only to the selected modified round, not the whole mixed stack.
- `ammo_effects` adds ammo-effect ids; `remove_ammo_effects` removes them. Both default to empty
  lists. Removals happen before additions. The selected round's effects are used for misfires,
  cycling and fouling before firing, and for projectile effects such as muzzle smoke. A failed
  firing attempt does not consume a round or its modifier count.
  Ammo effect tooltips label how many rounds have each effect when a stack is mixed.
- `price` and `price_postapoc` are per-modified-unit multipliers, both defaulting to `1`.
  Prices weight plain and modified units by their actual counts, including rounds loaded in
  magazines. A stack of 30 factory rounds and 10 half-price handloads costs as much as 35 factory
  rounds, not 20 or 40.
- A unit carries at most one stack modifier; different modifiers describe separate units.

## Item variants (for modders)

For items that differ only in looks, price, material and the parts they break down into, give the
item type variants instead of new item types:

```json
{
  "type": "item_variants",
  "id": "jewelry_ring",
  "variants": [
    {
      "id": "ruby_gold_ring",
      "name": { "str": "ruby and gold ring" },
      "description": "…",
      "weight": 50,
      "price_multiplier": 0.33,
      "material": ["gold", "gemstone"],
      "components": [["gold_small", 2], ["ruby", 1]]
    }
  ]
}
```

- `"cosmetic": true` lets items of different variants stack. A stack of mixed pieces is named
  after the item type.
- A variant's `color` sets its glyph color in the terminal (a black belt is drawn black).
- A variant's `looks_like` names the tileset sprite to use (the variant id by default). If the
  tileset lacks it, the item type's sprite is used.
- A new item picks a variant by `weight` and keeps it.
- Name, description, price and material follow the variant.
- Disassembling a found piece yields the item type's own recipe plus the variant's `components`.
  A crafted piece yields what it was made from.
- Profession item lists can name it too: `{ "item": "judo_belt", "variant": "judo_belt_black" }`.
- An item group entry can name the variant: `{ "item": "jewelry_ring", "variant": "gold_ring" }`.
- A recipe can make a variant: `"result": "jewelry_ring", "result_variant": "gold_ring"` (with an
  `id_suffix` when several recipes share a result).
- Variant-specific fetch missions use `item_variant` and consume only matching variants.
- A `MIGRATION` with `"variant": "gold_ring"` maps an old item id onto the right variant.

## Bug fixes

- Removed roofs stay open after reload, preserving daylight and visibility. Generation-time roof
  filling no longer changes saved terrain. Unfinished new generation keeps its pending work in the
  save and waits for sibling worker levels and their postprocess hooks before completing
  (`src/map/mapbuffer.cpp`, `src/map/submap_load_manager.cpp`).
- Fusion sidebar construction no longer reads world terrain before game definitions load,
  fixing a title-screen crash when Pixel minimap initializes first. Live minimap sizing is unchanged
  (`src/panels.cpp`).
- Background world generation synchronizes the shared state found by ThreadSanitizer. Workers copied
  and freed NPC reference counts concurrently (`shared_ptr_fast` used single-threaded counts), filled the
  nested-mapgen chunk cache on pieces shared between workers, and cleared the smart-safe-mode reach
  cache while the main thread read it; the string-id interner inserted and looked up strings
  concurrently; and every translated string cached its last result per call site without locking.
  All five are synchronized now (the translation caches per thread); ThreadSanitizer caught each on
  the real generation path, and the NPC race also crashed on a freed NPC.
- Generated vehicles stay detached until map integration, so construction, door initialization
  and dismantling do not invalidate the live map from worker threads. Map loading and insertion
  refresh the relevant caches on the main thread.
- Concurrent string-ID lookups publish their cached integer IDs atomically. Monster flag
  statistics use atomic counters, null-item references are per thread, and RGB conversion cache
  hits copy values while holding the cache lock.
- NPC registry lookups and movement share insertion's lock, and ID allocation is synchronized.
  NPC loading keeps reload notifications raised during its snapshot. Saving, quickloading and
  setting up another world finish pending lazy generation before reading or clearing world state.
- Faction validation, membership changes and iteration share a scoped lock. NPC faction changes
  hold it through the complete transition, so workers cannot overwrite another NPC's membership.
- Shared translation objects synchronize their cached results and copies. Concurrent item-name
  lookups keep the cached plural count paired with its translated string.
- Removing nested food from vehicle cargo reads its owning part's temperature directly, even
  before the vehicle is registered on the map. Wreckage construction no longer reports a
  missing vehicle or incorrectly ages frozen food inside containers.
- Vehicle weather updates regenerate uniform terrain omitted from saves when panels extend
  past the loaded map. This avoids a missing-submap debug popup and preserves solar output.
- Starting any activity (crafting, for example) next to NPCs crashed: a range-for loop iterated a
  temporary that was already destroyed.
- Repeating the last craft crashed after save, quit to menu and reload in one session
  ([upstream #10083](https://github.com/cataclysmbn/Cataclysm-BN/issues/10083)).
- Generating the collapsed office tower crashed
  ([upstream #9875](https://github.com/cataclysmbn/Cataclysm-BN/issues/9875)).
- The electromagnetic unit crashed when pulled metal hit a monster
  ([upstream #9354](https://github.com/cataclysmbn/Cataclysm-BN/issues/9354)).
- Character creation's overview no longer draws stats on top of their labels in the terminal.
- NPC "Size up stats" said "Hungry" for well-fed followers; the check was inverted
  ([upstream #10447](https://github.com/cataclysmbn/Cataclysm-BN/issues/10447)).
- A missed mutation attack reprinted the previous hit's damage
  ([upstream #1287](https://github.com/cataclysmbn/Cataclysm-BN/issues/1287)).
- An item made of no materials matched every "made purely of" (`M:`) search filter
  ([upstream #9617](https://github.com/cataclysmbn/Cataclysm-BN/issues/9617)).
- The list-items view described the stack's first item even when another group of the same item was
  selected ([upstream #870](https://github.com/cataclysmbn/Cataclysm-BN/issues/870)).
- Suppressed small-calibre guns go "plink!" again; the sound bands now match the newer loudness scale
  ([upstream #10415](https://github.com/cataclysmbn/Cataclysm-BN/issues/10415)).
- Starting as a delinquent logged an error: the super soaker's water was handed over still in its
  bottle (introduced upstream by #10533).
- Manual technique selection greyed out kicks for styles that keep kicking with a weapon in hand,
  such as Taekwondo ([upstream #10388](https://github.com/cataclysmbn/Cataclysm-BN/issues/10388)).
- Hacking a card reader opened only the doors within three tiles; it now opens the whole door
  line, like swiping the ID card ([upstream #10117](https://github.com/cataclysmbn/Cataclysm-BN/issues/10117)).
- The rope hanging below a vehicle ladder was invisible in the terminal
  ([upstream #10353](https://github.com/cataclysmbn/Cataclysm-BN/issues/10353)).
- Text formatting rejected argument numbers such as `%19$s` (the digit 9 was missing from the
  parser); saplings were never flagged `YOUNG`, so map extras that burn or infect trees skipped them.
- Followers in pain no longer take painkillers until they overdose
  ([upstream #10429](https://github.com/cataclysmbn/Cataclysm-BN/issues/10429)).
- Fixes from an adversarial review of the fork itself:
  - A `keybindings.json` saved by an older version (which stored every key) no longer undoes the
    control scheme; only keys you really changed count.
  - Quick stack and sort pile need a walkable straight line to a shelf, so nothing gets stashed
    through a window, bars or a fence.
  - Black powder counts stay right when a stack only partly fits in a vehicle trunk or container,
    and when stacks merge in your inventory. Black powder loot spawns as black powder again.
  - Old saves: unified batteries are trimmed to the new cell's capacity, and books folded into
    one item stay identified.
  - Classic really is upstream: setting it in `options.json` alone also turns bump attacks on,
    Y/N hotkeys on and one-click mouse movement off, and the extra "in the way" message is modern-only.
  - Attack commands never swap places with a pet or start talking to a friend; walking into an
    enemy under relaxation gas is refused before it costs any time.
- Fixes from a second adversarial review:
  - Picking an entry from the right-click tile menu did nothing; clicking "fire at" a monster
    aimed at the nearest hostile instead.
  - Built-in color themes left the terminal palette changed after quitting.
  - Black powder rounds loaded in a revolver lost their modifier when an older save was loaded.
- Loading is faster: item migrations finalize in one pass over item groups, and the JSON reader
  skips strings and whitespace straight from the stream buffer. In testing, the core data load and
  check went from 734 s to 118 s, and a new game starts in about 18 s.
- In the modern scheme the wait menu's "4 2 hours" and "6 6 hours" entries did nothing: `4` and `6`
  are the default left and right menu keys, and that swallowed the hotkey before the entry was
  looked up. An entry hotkey now wins over the horizontal keys. (Classic menus never register
  left and right, so `4` and `6` already worked there; the alarm menu's keys were broken the same
  way in the modern scheme and work now too.)
- Driving a vehicle that blocks the view painted the tiles it hid behind it black in the terminal;
  the memory of the ground stays where the tiles view already kept it
  ([upstream #10452](https://github.com/cataclysmbn/Cataclysm-BN/issues/10452)).
- Opening vehicle controls while remote-controlling a vehicle read part `-1` of its part list and
  could crash; it now opens the remote vehicle's controls
  ([upstream #5413](https://github.com/cataclysmbn/Cataclysm-BN/issues/5413)).
- Dropping or losing worn clothes all at once (death, a dropped inventory) kept the Stylish morale
  bonus, and the morale self-check later reported `Morale "Stylish" is inconsistent`.

## Playtesting

`tests/e2e/playtest.py` builds a situation for a fork feature in a fresh game and hands the game to
you:

```sh
python3 tests/e2e/playtest.py --list                 # the scenarios
python3 tests/e2e/playtest.py crafting               # play it in this terminal (tmux; Ctrl+B D leaves)
python3 tests/e2e/playtest.py status_effects --tiles # reopen the same game in the tiles window
python3 tests/e2e/playtest.py safe_mode --no-attach  # print the screen and close
```

Each run starts a new game in `/tmp/bn-playtest/<scenario>/` with the curses binary, runs the
scenario's Lua next to the player and prints what to check. `--scheme classic` tries the classic
keys. `--tiles` saves, then opens the save in `cataclysm-bn-tiles`.
The `stress` scenario puts 120 zombies around reinforced glass for checking smart safe mode and
edge-arrow responsiveness. The tiles launch uses a private `XDG_CONFIG_HOME` under the scenario
directory, so playtesting does not overwrite your normal tiles options.

A decision model can play a scenario by itself:

```sh
python3 tests/e2e/agent_playtest.py --scenario fork_features --models text --turns 30 \
        --report-dir /tmp/playtest-fork
```

With an OpenRouter key, the free OpenRouter models play instead; the key is read from the
environment or from a `KEY=VALUE` file and is never printed:

```sh
OPENROUTER_ENV_FILE=~/.config/free-pool/env python3 tests/e2e/agent_playtest.py \
        --scenario fork_features --mode curses --models openrouter-text --turns 30 \
        --report-dir /tmp/playtest-fork
```

The nightly GitHub Action uses the `OPENROUTER_API_KEY` repository secret for its live legs
(`openrouter-text` in the terminal build, `openrouter-vision` with screenshots in tiles).

It reads the state each turn, picks one action from the keys the current screen accepts, sends it and
writes one transcript line per turn plus a report naming any defect it found. `--dry-run` needs no
API key and opens no socket, so it doubles as the wiring check. Free models only: the pools, the free
daily allowances and what the console needs are in
[`docs/fork/agentic-playtests.md`](docs/fork/agentic-playtests.md). The deterministic suite below
stays the gate; a model run adds evidence, it never replaces a check.

## Building

Same as upstream; see `docs/en/dev/building/cmake.md`. The presets need `clang`, `mold` and `ccache`
(`pacman -S --needed clang mold ccache`, or `mise install` for the CMake, Ninja, mold and ccache
versions pinned in `mise.toml`). The terminal version:

```sh
cmake --preset linux-curses
cmake --build --preset linux-curses --target cataclysm-bn
out/build/linux-curses/src/cataclysm-bn --basepath .
```

For an edit-compile-run loop, `bin/dev-iterate.sh` (`just dev`, which also needs `just` installed)
builds only the game with the `linux-curses-dev` or `linux-tiles-dev` (`--tiles`) preset, which is
`-O0 -g1` with `NDEBUG` and no tests, and loads world `dev` and its first character from an isolated
`out/dev-userdir/`. Both presets build with `USE_XDG_DIR` and `USE_HOME_DIR` off, so saves, config
and logs stay there instead of your normal profile. Create the world and a character from the main
menu once; without a character the game would quit immediately, so the launcher then opens the main
menu instead. `--no-run` builds and exits and refuses game arguments, so it is safe for automation.
It is an iteration build: asserts are off, the game is slower, and `-g1` is not enough for gdb, so
run targeted validation and performance checks with `linux-curses` or `linux-full`. See `--help` and the
"Quick iteration" part of `AGENTS.md`.

## Releases

Successful Windows and Linux package builds, unit/data checks and updater checks publish prerelease
candidates; pushes to `main` reserve the next semantic patch version at the exact source commit.
`fork-promote.yml` runs the nightly deterministic full E2E suite on the selected candidate's exact
SHA; it can also be dispatched from `main`. Only a complete pass promotes the same release to
stable, reusing its existing assets without rebuilding or moving its tag. Failures, timeouts and
cancellations leave the previous stable release in place. Model playtests and screenshots provide
evidence, not promotion approval.

The default Windows updater continues to use GitHub's `releases/latest` endpoint and installs
stable releases only; candidate publication does not change what it offers.
See [the release guide](docs/fork/releasing.md) for versioning, publication and promotion.

## Upstream merges

The fork follows upstream `main` with plain merges. When upstream adds black powder ammo
(`bp_*`) or items the fork folded into variants, fold them the same way: the new items become
migrations so old saves keep working, and loot entries keep the black powder `stack_modifier`.

The **Upstream feature issues** workflow runs daily or on manual dispatch. It reads upstream
`main` only and files one issue per clear feature: a non-merge conventional `feat:` or
`feature:` commit outside the `balance` scope. Issues are labelled `upstream-candidate` and
grouped by the upstream PR reference — including PRs merged with a merge commit — so several
commits of one feature share a ticket. Every other new commit, including `feat(balance)`, stays in
[the review tracker](https://github.com/Kenja-mc/Cataclysm-BN/issues/3) as a checklist row.
Commits at or below the fork's upstream merge base are already merged and are skipped.

Feature issues and checklists are not approvals: reject balance changes and choose useful UI,
control or item-folding changes manually. Closing a feature issue records rejection; later commits
for it are listed in the tracker, and the watcher never reopens or refiles it. Every write carries
a stable marker, so a failed run is safe to rerun; the tracker checkpoint advances a batch at a
time, only after that batch's issues and rows exist. CI never writes to the upstream and never
ports code automatically. Close the tracker to stop reporting; the workflow then exits without
writing and the daily job stays green. The tracker's CI-owned description is refreshed in place
when the workflow changes, leaving human notes alone. `--dry-run` prints the pending issues and
rows without writing, and `--self-check` runs offline before any API call: it covers
classification, PR grouping (including merge commits), deduplication, untrusted text, the merge
gate, the closed-feature fallback, the stop switch, tracker description migration, truncated
comparisons and partial-failure reruns.

## Future work

- [Agentic UI/UX QA in CI](https://github.com/Kenja-mc/Cataclysm-BN/issues/1): review real
  terminal and tiles captures with human triage; deterministic end-to-end checks gate stable promotion.
- [Build speed](https://github.com/Kenja-mc/Cataclysm-BN/issues/17): evaluate a game PCH, a faster
  test build type and one shared `_deps` checkout.
- [Simple seamless co-op](https://github.com/Kenja-mc/Cataclysm-BN/issues/2): evaluate the BN
  co-op port and related projects before choosing an implementation. No multiplayer behavior is
  enabled by this ticket.

## Unit tests

Run relevant upstream Catch2 tests (`cata_test`) for changed core behavior. For a full run,
upstream CI uses file shards on a software GPU, and the vision tests need that setup: Xvfb and the
software Vulkan ICD (Lavapipe, from `vulkan-swrast`) must be installed, and `VK_DRIVER_FILES`
must point at the ICD, then

```sh
cmake --preset linux-curses
cmake --build --preset linux-curses --target cata_test
Xvfb :99 &
DISPLAY=:99 VK_DRIVER_FILES="$HOME/.local/lavapipe/usr/share/vulkan/icd.d/lvp_icd.json" \
  build-scripts/run-linux-test-shards.ts --mode file-tags out/build/linux-curses/tests/cata_test -- --gpu-backend=software
```

Without the ICD the `20-visibility` shard fails to create a GPU device. For one shard or test case,
run `out/build/linux-curses/tests/cata_test` directly with `CATA_TEST_COMPUTE_ACCELERATION=cpu` and
a Catch2 filter. Running every test in one process is not supported upstream either: some tests
leave the map shifted for the next one.

Dynamic music transitions are smoked with real SDL audio instead of a committed C++ test, because
the fork does not add C++ unit tests for fork features. The smoke uses a throwaway soundpack
outside the repo:

1. Create `soundpack.txt` and a `musicset.json` there with `title`, `explore` and `danger`
   playlists. Point `title` and `explore` at two short synthetic tones of different pitch (for
   example, three-second sine waves made with `ffmpeg`/`sox`) and point `danger` at a missing
   file. Nothing from this pack is committed.
2. Select it in a sound-enabled build with music enabled, then switch from `title` to an
   `explore` context. Two tones must overlap for about two seconds rather than cutting.
3. Spawn and remove a hostile: `danger` starts at once, holds through the release window, and
   returns to the previous context after the minimum play time.
4. Trigger the broken `danger` context and confirm the `title` tune plays instead.
5. Delete the scratch pack.

The deterministic e2e checks still cover the context ids and fallback through
`tests/e2e/dynamic_music.py` and `tests/e2e/music_fallback.py`; this smoke is only for the audible
mixer behaviour.

The hidden `[benchmark][smart_safemode]` cases measure 12 blocked route searches and the
over-budget conservative stop separately. Monster-list timings are steady-state scans; they do
not include the first-sighting safety check. Arrow timings include fresh-turn route work.

## End-to-end tests

The verification lanes are already separate:

| Lane              | Runner                                   | Purpose                                        |
| ----------------- | ---------------------------------------- | ---------------------------------------------- |
| Core Catch2       | `build-scripts/run-linux-test-shards.ts` | Core behavior, including some fork regressions |
| Fork E2E          | `python3 tests/e2e/run.py`               | Fork features exercised through the real game  |
| Harness lifecycle | `python3 tests/e2e/test_lifecycle.py`    | Process ownership, interruption and cleanup    |

The fork E2E run does not run the core Catch2 suite. Run each lane independently; neither replaces
the other. Memory snapshots and reusable save templates remain a
[future experiment](docs/fork/e2e-state-reuse-research.md), not part of this runner.

Local pre-push checks follow the changed paths: affected feature tests and smoke checks for
features, relevant lifecycle checks and affected modules for harness/shared-fixture changes,
and data validation for data changes. Docs-only edits need no gameplay run. The full suite is a
nightly stable-promotion gate, not a requirement before each push or candidate publication.

`tests/e2e/run.py` starts the terminal build inside tmux, creates a character and plays through the
fork features by sending real key presses and reading the screen. It needs `tmux` and a built
`cataclysm-bn` binary. The harness looks in `out/build/linux-curses/src`, then the repo root, then
the legacy `build/src`.

Each feature has its own module under `tests/e2e/` with a `TESTS` list; `run.py` is only the
runner and registry. A test that takes the shared game `g` runs on the runner's main game. A test
that needs other options borrows a game for its option profile from `fixtures.py`. A run keeps at most
12 games alive, split between its processes, and closes the longest-idle ones first. Each game holds
about 900 MB; keeping every profile alive once used 46 GB and ran the machine out of memory.

```sh
python3 tests/e2e/run.py                 # whole suite, two processes
python3 tests/e2e/run.py --tier=smoke    # one test per module
python3 tests/e2e/run.py --list          # every registered test, its module and recorded time
python3 tests/e2e/run.py wasd_ jewelry   # only tests whose name contains a substring
python3 tests/e2e/run.py --serial --keep # one process; leave the main game open afterwards
```

Do not run unrelated heavy work alongside the suite. Each process uses a private tmux server,
world and user directory. `--shard=I/N` runs one of N shards; tests are assigned
longest first to the lightest shard using `tests/e2e/durations.json`, then run in suite order.
Use the `--parallel=N`, `--shard=I/N`, `--durations=PATH` and `--tier=` forms with `=`; unknown
options are errors. Test-name filters that match nothing are errors; empty shards skip game
startup.

For an interruptible local run, launch independent shards and retain their logs instead of using
the parallel coordinator's temporary logs. For example, create `out/e2e/local` and run:

```sh
script --quiet --return --flush --log-out out/e2e/local/shard-0.log -- \
  python3 -u tests/e2e/run.py --shard=0/8 --durations=out/e2e/local/shard-0.json
```

Repeat for indices 0 through 7, with at most two running together. A completed shard needs exit
status zero and passing-duration keys matching every test assigned to it. Restart an interrupted
or failed shard in full, with a new attempt log; fixtures share state within a shard. This is manual
batching, not automatic checkpoint/resume. Keep the same binary, source, data, test registry,
selection and durations manifest across all batches; if any changes, start a new run rather than
combine stale results. Local timings stay under `out`, never in the checked-in durations manifest.

`--durations=<path>` writes only this run's passing tests' elapsed seconds. CI uploads its timing
file; `python3 tests/e2e/merge_durations.py <timing files> --write` merges CI timings into the
checked-in manifest, so the shard split follows CI instead of a fast local machine.
Refresh the manifest only from a successful full run, and rerun the suite afterward: updated
timings change which tests share a game.

CI playtests do not start automatically on pushes or pull requests. Nightly and manual runs
use `.github/workflows/fork-playtest.yml`; manual runs can select the suite, model playtests
and screenshots independently. Nightly promotion requires a complete passing run of the shared
`.github/workflows/fork-e2e.yml` suite on the selected candidate's exact SHA. A manual playtest
run is evidence only and does not promote a release.

The tiles checks also need the tiles binary, ImageMagick's `magick`, Xvfb, the X11/XTest libraries
and a software Vulkan driver:

```sh
python3 tests/e2e/tiles.py minimap --vk-icd /path/to/lvp_icd.json
python3 tests/e2e/rendering.py --vk-icd /path/to/lvp_icd.json
python3 tests/e2e/lighting.py --vk-icd /path/to/lvp_icd.json
python3 tests/e2e/hud_tiles.py --vk-icd /path/to/lvp_icd.json
python3 tests/e2e/pointer_tiles.py
```

Run these sequentially with no other heavy work. They use private displays, saves and options;
their artifacts show the actual native ON/OFF pixels, not mocked widgets.
The shared curses inventory fixture has debug storage independent of random starting clothes.
The checks also isolate reload inventories and use an unseen NPC call for sound-marker lifetime,
so earlier weapons, automatic over-capacity drops and wind-masked footsteps do not change the fixture.
The targeting fixture starts with a real bound, loaded gun; the separate reload check drives
the reload UI. Lua setup refuses to type into the game if its console did not open.
The wall-search fixture clears rolled creatures and pins its zombie behind the wall; it checks
that the target is unseen before removal and visible afterward, alongside the search results.
The dynamic-music checks park every monster, record the baseline
`gapi.music_context()` and `gapi.music_playlist()`, and then observe `danger` as soon as a hostile
is in the bubble and the baseline playlist again after the hysteresis delay; a second game with
the option off stays on `title` even with a hostile present. `tests/e2e/music_fallback.py`
installs a soundpack with only a `title` playlist and forces the danger context, so
`gapi.music_context()` reads `danger` while `gapi.music_playlist()` reads `title`; the curses
build loads no playlists, so the same check pins that a missing context playlist resolves to
`title`. `gapi.music_context()` only reports the requested context, so the fallback is observable
through `gapi.music_playlist()`.

## Performance checks

In a native debug world with all recipes unlocked, opening the weapon category (528 entries)
took 20.9 ms with the part preview and 21.7 ms without it. Warm medians over five further opens
were 14.6 and 15.5 ms. These include tmux input/capture overhead; they do not establish that the
preview is faster. The 250-producer-batch case showed the native 7 minute 30 second per-batch
estimate without expanding a recursive plan.

Smart threat checks limit fresh route work to 12 searches and reuse turn results. The native
benchmark measured 100 sealed searches at 1.10 ms and the bounded 12-search case at 1.09 ms; before
the closed-in area was reused they took 78.0 ms and 6.56 ms. 100 conservative over-budget stops
measured 607 ns. A warm monster-list scan measured 104 µs with the option off and 108 µs with it on.
A new turn still pays for fresh routes; the warm number does not describe first sighting. In the
curses Fusion layout, a turn with 120 sealed-out zombies fell from about 28 ms to 10-12 ms.

## Fork guide

The [fork guide](https://kenja-mc.github.io/Cataclysm-BN/guide/) uses this repository's item,
recipe, terrain, monster and mod data, rather than upstream's database. In the modern scheme an
item's menu opens the guide with `J`; the map has no guide key in Modern. Options → Interface →
Hitchhiker's Guide URL can still point to another guide.
The documentation workflow rebuilds the guide when game data, tiles or guide scripts change.
Each dataset identifies its source commit; local exports with modified game data are marked
`-dirty`. `stable`, `nightly` and `latest` resolve to the same current fork snapshot, not three
different game releases. Moving aliases fetch current data before showing cached copies;
offline cached data remains available. Tile sheets retain their supplied credit and license files.
The GPL-3.0 guide app publishes its license and the modified corresponding source alongside the
site, including the fork's source-link, routing, cache freshness and sitemap changes.

To build it locally, install Deno, Node.js, pnpm and ImageMagick, then run `deno task guide:data`
and `deno task guide:build`. The app is pinned to
[`ushkinaz/cbn-guide@2bb50621`](https://github.com/ushkinaz/cbn-guide/tree/2bb50621d52e5ed7707631cb60b9a5d128b8670b).
`DATA_BASE_URL` can override the deployed dataset URL for a private preview.
