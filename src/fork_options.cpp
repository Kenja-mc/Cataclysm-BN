#include "fork_options.h"

#include <string>
#include <vector>

#include "icon_font.h"
#include "options.h"
#include "translations.h"

auto add_fork_interface_options( options_manager &options ) -> void
{
    const auto interface = std::string( "interface" );
    options.add( "CONTROL_SCHEME", interface, translate_marker( "Control scheme" ),
                 translate_marker( "Modern: WASD movement, Space for contextual interaction, Inventory for item actions and crafting, and Enter for secondary menus.  Shift plus movement looks, Ctrl plus movement peeks, Shift+X opens the movement mode menu, and Tab cycles targets.  Classic: the original vi-keys and numpad layout, with capital Y/N prompts.  Both schemes allow attacks by walking into enemies.  Your own key changes are kept either way." ),
    { { "modern", translate_marker( "Modern (WASD)" ) }, { "classic", translate_marker( "Classic" ) } },
    "modern" );

    options.add( "CONTEXT_KEYHINTS", interface, translate_marker( "Menu key hints" ),
                 translate_marker( "If true and the Controls sidebar panel is enabled, show the current menu's keys in the panel and a one-line footer above full-screen menus.  Closing a menu restores map keys.  If false, keep the map-only Controls strip." ),
                 true
               );

    options.add( "ACTION_COSTS", interface, translate_marker( "Show action costs in item menus" ),
                 translate_marker( "If true, each item menu row shows its time and main effect after the label, dimmed: wearing time and added encumbrance, wielding time and where the held weapon goes, eating time with calories, quench and joy, reading time, unloading and disassembling time.  Rows without a computable cost show only their label." ),
                 true
               );

    options.add( "MOUSE_TILE_SELECTION", interface, translate_marker( "Mouse tile selection" ),
                 translate_marker( "If true, hovering a map tile highlights it and shows its contents.  With mouse movement off, right click selects a tile or target without taking a turn; left click attacks the clicked hostile.  With mouse movement on, left click performs the suggested action or walks there and right click lists options.  If false, hovering shows no highlight, while clicks still use the reticle when mouse movement is off." ),
                 true
               );

    options.add( "MOUSE_MOVE", interface, translate_marker( "Mouse movement" ),
                 translate_marker( "Allow map mouse clicks to move your character.  Off in Modern: right click selects and left click attacks without walking.  On in Classic to preserve upstream click-to-walk." ),
                 false
               );

    options.add( "CLICK_AGAIN_TO_GO", interface, translate_marker( "Click again to go" ),
                 translate_marker( "Only applies in Modern with Mouse movement off.  If true, the first click on a distant tile selects it and shows the path, and a second click goes there and opens, picks up or examines what you clicked.  Right click lists the same actions.  With a hostile in view you take one step at a time.  If false, map clicks never move your character." ),
                 true
               );

    options.add( "MODERN_LIST_MOUSE", interface, translate_marker( "Modern list mouse" ),
                 translate_marker( "Only applies in Modern.  If true, confirm a list row with a double click: the first click selects it and the second runs the row's Enter action, including any confirmation prompt.  Right click keeps opening a row's existing action menu where a list has one.  Space confirms the highlighted row unless the list already binds Space to something else.  Off, or in Classic, the lists that used to confirm on one click act at once again.  Lists where a click marks or compares items, and lists that already used two clicks, keep their current behaviour." ),
                 true
               );

    options.add( "ARROW_KEY_AIM", interface, translate_marker( "Arrow keys aim" ),
                 translate_marker( "Sword of the Stars: The Pit style.  If true, the arrow keys move a targeting reticle over the map instead of walking, without spending a turn.  In Modern, the fire command attacks a selected hostile within your melee weapon's reach, or aims at it with a firearm.  With a melee weapon and no hostile selected, it attacks the nearest hostile in reach.  With a firearm and no hostile selected, it opens normal gun aiming.  Esc, walking or any other action that takes a turn takes the reticle away.  Turn it off to walk with the arrow keys." ),
                 true
               );

    options.add( "SHOT_PREVIEW", interface, translate_marker( "Shot preview" ),
                 translate_marker( "On in Modern, off in Classic.  The aiming window marks the first cover on the line of fire in red and names it, lists the creatures in the way, behind the target and inside the stray cone, adds the tiles the target may advance during each aim mode, and shows the aiming mode's hit chance beside the target.  A click on another creature retargets, and a click on the current target fires." ),
                 true
               );

    options.add( "SAFE_CLICK_WALK", interface, translate_marker( "Safe click-to-walk" ),
                 translate_marker( "Only applies when Mouse movement is on.  If true, with a hostile in view left-clicking a far tile moves one step, and walking to a distant tile asks for a second click to confirm." ),
                 true
               );

    options.add( "CRAFTING_PART_CHAINS", interface, translate_marker( "Crafting part chains" ),
                 translate_marker( "If true, the crafting menu marks a missing component you could craft right now, distinguishes craftable parts from missing uncraftable ones, shows a parts panel with the part recipe and estimated extra crafting time, and offers to jump to that recipe." ),
                 true
               );

    options.add( "CONTEXTUAL_INTERACT", interface,
                 translate_marker( "Contextual interact" ),
                 translate_marker( "In Modern, Space interacts with a selected nearby visible tile, or lists nearby actions when nothing is selected.  Jump and smash require an explicit choice.  Off and in Classic, Space keeps the original examine behavior.  This option governs Space, not Modern contextual mouse clicks." ),
                 true
               );

    options.add( "NPC_UI", interface, translate_marker( "NPC interface" ),
                 translate_marker( "If true, the chat menu offers a follower command palette for viewing and changing follower rules without entering dialogue." ),
                 true
               );

    options.add( "BUMP_ATTACK", interface, translate_marker( "Attack by walking into enemies" ),
                 translate_marker( "If true, moving into a hostile creature attacks it.  If false, use the attack command instead, so a stray step never starts a fight." ),
                 true
               );

    options.add( "SMART_SAFEMODE", interface, translate_marker( "Smart safe mode" ),
                 translate_marker( "If true, safe mode, the 'hostile spotted' interruption, noise interruptions and auto-explore ignore monsters that cannot reach you soon: fleeing monsters, immobile monsters that are not next to you, and monsters with no route to you, counting doors they can open or smash.  Monsters with ranged or leaping attacks always count, and noises from monsters that are not hostile never interrupt.  Turn it off to stop for every spotted hostile and noise." ),
                 true
               );

    options.add( "UNPACK_TAKE_LIST", interface, translate_marker( "Unpack into a take list" ),
                 translate_marker( "If true, unpacking a kit opens a list of its contents so you can take what you want; the rest drops on the floor and taking costs the same moves as picking it up by hand.  If false, every content drops on the floor at once, as upstream does." ),
                 true
               );

    options.add( "SHOW_WELCOME", interface, translate_marker( "Show welcome card" ),
                 translate_marker( "If true, the next new game starts with a short card explaining the controls." ),
                 true
               );

    options.add( "HUD_WEATHER_BOX", interface, translate_marker( "Weather box" ),
                 translate_marker( "A map box with weather and known temperature, date/time and the sun or moon, light, and wind.  Exact time needs a clock; temperature needs a thermometer.  The grouped sidebar layout puts these readings in the sidebar instead." ),
    {
        { "top_left", translate_marker( "Top left" ) }, { "top_right", translate_marker( "Top right" ) },
        { "bottom_left", translate_marker( "Bottom left" ) }, { "bottom_right", translate_marker( "Bottom right" ) },
        { "off", translate_marker( "Off" ) }
    },
    "top_left" );

    options.add( "HUD_COMBAT_BOX", interface, translate_marker( "Status box" ),
    translate_marker( "A map box for your weapon, chosen fighting style, stance and needs that call for attention.  Text only keeps labels.  The grouped sidebar layout puts these readings in the sidebar instead." ), {
        { "top_left", translate_marker( "Top left" ) }, { "top_right", translate_marker( "Top right" ) },
        { "bottom_left", translate_marker( "Bottom left" ) }, { "bottom_right", translate_marker( "Bottom right" ) },
        { "off", translate_marker( "Off" ) }
    },
    "top_left" );

    options.add( "HUD_VEHICLE_BOX", interface, translate_marker( "Vehicle box" ),
                 translate_marker( "Vehicle speed, fuel, heading, engine state and battery, shown aboard a vehicle or when remote-controlling one.  The grouped sidebar layout puts these readings in the sidebar instead." ),
    {
        { "top_left", translate_marker( "Top left" ) }, { "top_right", translate_marker( "Top right" ) },
        { "bottom_left", translate_marker( "Bottom left" ) }, { "bottom_right", translate_marker( "Bottom right" ) },
        { "off", translate_marker( "Off" ) }
    },
    "bottom_right" );

    options.add( "HUD_CORNER_BARS", interface, translate_marker( "Compact corner bars" ),
                 translate_marker( "Shows the weather and status readings as one-row bars in the map corners instead of boxes.  The status bar carries the needs summary when the row has room for it.  The sidebar keeps the panels it would otherwise hide." ),
                 false );

    options.add( "HUD_WINDOWS", interface, translate_marker( "Floating HUD windows" ),
                 translate_marker( "Shows the HUD readings as titled windows over the map in the labels, labels-narrow and grouped layouts: weather, combat, needs, limbs, stats, movement, weight, compass, log and vehicle.  Click a title's [-] to collapse a window to its title row, which keeps one line of live state; click the title to restore it.  Click a title, move the pointer and click again to move a window, which stays inside the map and never covers the sidebar.  Positions, collapse and visibility are saved with the character, and the Sidebar Options menu toggles the same windows without a mouse.  The weather, status and vehicle box options still choose each window's first corner.  Turn this off to keep the fixed corner boxes and sidebar panels; the classic and compact layouts always keep their combined panels." ),
                 true );

    options.add( "DRIVING_DASHBOARD", interface, translate_marker( "Driving dashboard" ),
                 translate_marker( "Show expanded driving instruments in Fusion's vehicle card and floating vehicle windows: speed, cruise, heading, engine, fuel, battery and aircraft takeoff state.  Turn this off to keep the compact vehicle reading." ),
                 false );

    options.add( "HUD_ICONS", interface, translate_marker( "Box icons" ),
                 translate_marker( "Icons in the weather, status and vehicle boxes.  Icon font draws Material Design Icons and human stance figures; the graphical version bundles it, and a terminal needs a Nerd Font.  Unicode uses common symbols.  Text only uses ASCII labels and works everywhere." ),
    { { "unicode", translate_marker( "Unicode" ) }, { "nerd", translate_marker( "Icon font" ) }, { "ascii", translate_marker( "Text only" ) } },
    icon_font::bundled() ? "nerd" : "unicode" );

    options.add( "CONTAINER_HIGHLIGHT", interface, translate_marker( "Highlight containers" ),
                 translate_marker( "Tint the container the pointer selects.  A yellow tint means its contents are visible now; a cyan tint means you have looked inside it before.  Containers whose contents you have never seen stay untinted, so hidden loot is never revealed." ),
                 true );

    options.add( "SHOW_TIPS", interface, translate_marker( "Show first-time tips" ),
                 translate_marker( "If true, a one-line tip appears in the message log the first time your character gets hungry, hurt, sees a hostile and so on." ),
                 true
               );

    options.add( "YN_HOTKEYS", interface, translate_marker( "Answer Yes/No prompts with Y and N" ),
                 translate_marker( "If true, pressing Y or N answers a Yes/No prompt at once.  If false, they only select a button: confirm with Enter or a click, cancel with Esc." ),
                 false
               );
}
