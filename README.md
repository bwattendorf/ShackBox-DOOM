# Doom for the IC-705 with ShackBox

A card app, `DOOM.BIN`: Doom on the screen of an IC-705 running
[ShackBox](https://github.com/bwattendorf/ShackBox).

This is not an Icom product or update, and not one of id Software's.

**Status: PC-tested in ShackBox's simulator. It has not run on a radio yet**,
so its speed there is not known. No sound.

## The game's data

Doom needs a data file, a WAD. None comes with it. Put one on the radio's card
in `\SHACKBOX\APPDATA\DOOM\`, under one of these names:

| File | What it is |
|---|---|
| `DOOM.WAD`, `DOOM2.WAD` | your own copy of the game |
| `DOOM1.WAD` | the shareware episode |
| `FREEDM1.WAD`, `FREEDM2.WAD` | [Freedoom](https://freedoom.github.io) phase 1 and 2, free: rename `freedoom1.wad` and `freedoom2.wad` |

With more than one there, the first in this order is used: DOOM, DOOM2, DOOM1,
FREEDM1, FREEDM2. Only Freedoom phase 1 has been tried.

## Playing

| Control | In the game | In a menu |
|---|---|---|
| MAIN dial | turn | |
| MULTI dial | change weapon | up and down |
| MULTI push | open | enter |
| RUN | walk on until touched again | up |
| BACK | walk back | down |
| < STEP, STEP > | step aside | less, more |
| FIRE, OPEN, WEAPON | as they say | enter, yes, no |
| MENU | the menu | back |

SAVE GAME saves at once: the map and the skill are its name. Saved games are
files `SAVE*.*` in the same folder. The PTT does nothing in the game: an app
made with the ShackBox SDK cannot transmit.

## Build

With the ShackBox SDK of v1.0.0-rc.3 or later:

    python3 sdk.py build DOOM
    python3 sdk.py test DOOM --new-card      # then put a WAD into its card image

## Licence

**GPL-2.0** (COPYING), without any warranty. Doom is Copyright (C) 1993-1996
id Software, Inc.; the source here is that of
[Chocolate Doom](https://www.chocolate-doom.org) (Copyright (C) 2005-2014 Simon
Howard and others) as made portable in
[doomgeneric](https://github.com/ozkl/doomgeneric) by ozkl, commit e257a09.
None of them endorses this.

Ours are `DOOM/doom_app.c`, `DOOM/own/own.h`, `DOOM/own/doom_sys.h` and
`DOOM/own/doom_port.c`. The other files in `DOOM/own` are doomgeneric's: the
headers as they were, each `.c` with `doom_sys.h` included on top. `m_menu.c`
also saves a game without asking for a name. Its files for other computers are left out.

The ShackBox app kit, LVGL, FreeRTOS and the TI Wi-Fi driver (MIT, BSD) are
linked in. No file from here may be copied into ShackBox, which is MIT.
