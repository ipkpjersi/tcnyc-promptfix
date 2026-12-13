# PromptFix

Makes the Fusion Fix name the right controller buttons in True Crime: New York City's
prompts under Wine and Proton.

## The problem

With a controller, the Fusion Fix's prompts named the wrong buttons:

- "Pick Up Weapon" and the precinct door said Back; Y does it.
- The city map's Back said Y; B does it.
- Menus said LB for A, and lock-on said Shift.

The buttons themselves worked. Only the names were off.

Prompts name a control through the game's function at `0x63ed90` (console button mask to
name), which the Fusion Fix hooks. While the controller is in use, it looks up the action in
the current DirectInput action map and names the controller object in the action's
`dwObjID`. Under Proton, that field is not the controller's. It holds whatever the last
device to build the map left there, and `dwHow` says unmapped. Every name came out shifted:
"use" has the semantic `DIBUTTON_ANY(3)`, which is Y, but `dwObjID` `0x604`, which is object 6,
Back.

## The fix

An ASI plugin. The Fusion Fix itself puts each controller action on a button through its
semantic, `DIBUTTON_ANY(n)` with `n` in the bundled Xidi's order (A B X Y LB RB Back Start
LS RS LT RT), and the game's controls follow that. Around each name lookup, the plugin sets
`dwObjID` of those actions to button `n`, the object the Fusion Fix reads the name from. It
puts the old values back afterwards.

The game reaches the name function only through a jump at `0x4a0090`, and the plugin points
that jump at its own function. It changes nothing unless the game's bytes are as expected. A
Proton log with `+debugstr` shows `PromptFix: patched`.

## Installing

Needs the Fusion Fix, which brings the ASI loader (`d3d8.dll`) and loads plugins from
`scripts/`.

    cp PromptFix.asi  <game>/scripts/

To remove it, delete the file.

## Building

Needs MinGW-w64 for 32-bit Windows (`gcc-mingw-w64-i686` on Debian and Ubuntu).

    ./build.sh               # builds PromptFix.asi; installs it too if this folder sits in the game folder
    ./build.sh /path/to/game # builds and installs into that game's scripts/

## How it was found

A temporary logging plugin, in the same place, printed each prompt's button mask, the action
it maps to, the name it got and the action map's entries for that action, with semantic,
`dwObjID` and `dwHow`.

## Scope

The PC version of True Crime: New York City (image base `0x400000`) under Proton, with
ThirteenAG's Fusion Fix (CI build of 2026-12-10) and its bundled Xidi. Keyboard and mouse
prompts are unaffected.
