# CambZ on a bare co-processor

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.

This builds CambZ for a BBC Micro's co-processor with no operating system of its own. There is no
Panos: the program calls the host's operating system across the Tube itself, and has a C library
linked into it. It is cross-compiled on a modern machine, for

| `CPU=` | Co-processor |
|---|---|
| `ns32016` | Acorn's 32016 Second Processor, with its 32081 |
| `m68kfpu` | a 68020 or 68030 with a 68881 or 68882 |

Those two are tested. BrandySource's other CPUs should do too, but have not been tried with this.

## Building

The C library, the compilers' options and what drives the emulator are those of
[BrandySource](https://github.com/fordp2002/BrandySource), which must be a version with
`arch/ns32016` for the 32016. Its `tools/build_gcc_ns32k.sh` and `tools/build_gcc_m68k.sh` build the
compilers. Give its directory as a full path:

```
make -C bare BRANDYSOURCE=/home/me/BrandySource CPU=ns32016
make -C bare BRANDYSOURCE=/home/me/BrandySource CPU=ns32016 disc
```

The first makes `build/bare/ns32016/CAMBZ`, which is loaded and entered at &8000. The second also
makes `cambz.dat` beside it, an ADFS hard disc for an emulator, with CambZ and its games in the
directory `GAMES`. Making it again keeps your saved games.

## Playing

The 32016 starts at the `*` prompt of its ROM, and the 68030 at BrandySource's. Type:

```
DIR GAMES
CAMBZ ADVENT
```

Press the space bar after the picture. It then plays as it does on Panos, but files have the BBC's
own names, without types:

- `SAVE` asks for a name such as `MYGAME`. A game is not saved over the story being played, but take care with the
  names of the others.
- A story's picture has the story's name, in the directory `_pic` beside it: `GAMES._pic.ADVENT`. Without one,
  the file `TITLE` beside the story is shown, or `TITLE` beside CambZ.
- A game's own file of scores has up to five letters of the name it asks for, and `-t`: `sameg-t`.
- ZSnake takes only small letters, so turn CAPS LOCK off.

`CAMBZ` takes the same options as on Panos.

## How it differs

`bare.h` and `bare.c` are all that is new in the program: the screen, the keyboard and the clock. `bare.h` also chooses the build that `src/` has for a modern
machine, in which files go through the standard C library. The rest of `src/` is what Panos gets.

CambZ itself uses no floating point, so a 32081 or a 68882 makes it no faster.

## Testing

```
tools/fetch-stories.sh
make -C bare BRANDYSOURCE=/home/me/BrandySource CPU=ns32016 check
```

In the [Beebium](https://github.com/rob-smallshire/beebium) emulator, this plays the commands in
`tests/` in batch mode and compares the transcripts with those expected, and plays Adventure, ZSnake
and Zokoban with the keyboard: pictures, saving and restoring, timed keys and the cursor keys.
Pictures of the screen are left in `build/bare/ns32016/check`. The first line fetches the CZECH and
Praxix stories; without them, those two transcripts are left out.

Nothing has been tried on real hardware.

## Licence

`bare/` has CambZ's MIT licence. The program it makes also holds BrandySource's C library, which is GPL-3.0, and the
InfoTaskForce interpreter, for which no licence is stated ([LICENSE](../LICENSE)), so no compiled copy is kept here.
