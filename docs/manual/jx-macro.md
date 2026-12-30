# JX-MACRO — Macro

Eight big knobs with names. Each one moves up to four knobs of other modules at once, every one over its own range.

18 HP · Controller · [all modules](README.md)

<img src="img/jx-macro-front.png" alt="JX-MACRO front" height="380"> <img src="img/jx-macro-back.png" alt="JX-MACRO back (sockets)" height="380">

## What it does

A big patch has dozens of knobs, but only a few that you play. Put those on JX-MACRO: BRIGHTNESS can open the filter,
add a little drive and shorten the release in one move.

## How it works

```mermaid
flowchart LR
  K[big knob] --> P((+)) --> R1[range 1] --> A[a knob of another module]
  C[CV] --> P
  P --> R2[ranges 2 to 4] --> B[more knobs]
  P --> O[OUT, 0 to 10 V]
```

- A macro writes to its knobs only when it moves. In between you can turn them by hand.
- Opening a patch changes no knob.
- A knob that a macro moves wears a thin ring in the macro's colour: faint over its range, bright up to where it stands.

## Quick start

1. Click the name window **ASSIGN** and choose *Assign a knob*.
2. Touch the knob you want on any other module. A green lamp lights up under the macro.
3. Turn the big knob.
4. Click the name again to rename the macro, add knobs and set their ranges.

## Front panel

| Control | Range | What it does |
|---|---|---|
| Name | | Click: the name, *Assign a knob*, and every assigned knob with its settings. While it says TOUCH A KNOB, another click cancels. |
| Big knob | 0 … 100 % (0) | Moves the assigned knobs. |
| Lamps | 4 | How many knobs are assigned. Orange: the module of that knob is gone. |

Settings of an assigned knob:

| Item | What it does |
|---|---|
| Macro at 0 % | Where that knob stands when the macro is fully left. |
| Macro at 100 % | Where it stands when the macro is fully right. It may be lower: then it turns the other way. |
| Turn the range round | Swaps the two. |
| Let the knob go | Removes it from the macro. |

## Back panel (sockets)

`Tab` or `F2` turns the rack round.

| Socket | Signal | What it does |
|---|---|---|
| CV 1 … 8 | CV | Adds to the macro, 10 % per volt. |
| OUT 1 … 8 | CV 0–10 V | Where the macro is, for sockets instead of knobs. |

## Turn a macro from a MIDI controller

The module **Host MIDI CC Map** (Cardinal) turns any knob with a MIDI CC, also the big knobs of JX-MACRO.

1. Add *Host MIDI CC Map* to the patch (`Enter`, then type `map`).
2. Click an empty line in it.
3. Touch the big knob on JX-MACRO, then turn the knob on your controller.

From then on the controller turns the macro, and the macro its knobs. CC 1 is the mod wheel, which most presets already
use: take another number, or one move will do two things.

## Automate a macro in a DAW

The module **Host Parameters Map** (Cardinal) ties a knob to one of the parameters the plugin shows to the DAW as
*Parameter 1*, *Parameter 2* and so on.

1. Add *Host Parameters Map* to the patch.
2. Click an empty line in it. Set the number in the menu that opens (1 for *Parameter 1*) and close the menu.
3. Touch the big knob on JX-MACRO. The line now shows `P01` and the macro.
4. In the DAW draw automation for *Parameter 1* of PatchCore: bottom is 0 %, top is 100 %.

Give every macro a number of its own. The macro stays where the project was saved until the automation moves. A right
click on the line removes it. Automation of a MIDI CC works too, with the map from the section above.

## Everything it can do

- Eight named macros with up to four knobs each, on any module.
- A range of its own for every knob, also turned round.
- Moved by hand, by CV, from a MIDI controller or by automation in a DAW.
- An output from every macro for sockets instead of knobs.

A macro can reach another module in two ways:

| | Assigned knob | Cable from OUT |
|---|---|---|
| Moves | the knob itself, you see it turn | the sound behind a socket, the knob stays |
| Works with | every knob and switch | modules with a fitting CV socket |
| Range | from and to, set in the menu of the name | 0 to 10 V, how much it does depends on the socket |
| How many | up to four per macro | as many cables as you like |
| Best for | playing a patch, automation | adding to a knob that you still want to turn by hand |

## Patch ideas

- **One knob for a pad:** cutoff of [JX-FLT](jx-flt.md) 30 to 80 %, MIX of [JX-REV](jx-rev.md) 20 to 50 %, attack of
  [JX-ENV](jx-env.md) turned round.
- **Moving knobs that have no socket:** a slow [JX-LFO](jx-lfo.md) into CV 1.
- **Wheel:** the Mod Wheel of Host MIDI into CV 1, and the wheel moves four knobs.

## Good to know

- One knob can be held by one macro only. Assigning it again moves it to the new one, also from the MIDI map.
- `Ctrl+Z` takes back an assigned knob, a range and a name.
- Switches and stepped knobs can be assigned too; they click from step to step.

## See also

[JX-ATT](jx-att.md) · [JX-LFO](jx-lfo.md) · [Host MIDI](README.md)
