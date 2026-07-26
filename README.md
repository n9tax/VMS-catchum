# VAX Catchum

A port of **Catchum** — a Ladder-era, Pac-Man-style maze game — to
**OpenVMS/VAX**, written in C for real DEC terminals.

Eat every dot ( `.` ) in the maze while four ghosts ( `A` ) chase you. The
ghosts pick a random non-reversing direction at each intersection and turn to
follow the walls between them. Grab a power pellet ( `O` ) and the tables turn:
the ghosts go edible ( `a` ) and you can eat them for an escalating bonus
(200 → 400 → 800 → 1600). Slip through the side tunnels to pop out the far side
of the maze. Clear every pellet to advance to the next level — the game is
**endless**, getting faster (and the ghosts stay edible for less time) as you
climb. A touch from a live ghost costs one of your three lives; run out and it's
game over.

![VAX Catchum gameplay](images/gameplay.gif)

It is built on the same foundation as its sister project
[VAX Ladder](https://github.com/n9tax/vaxladder): the same tiny platform layer
(`plat.h`) and the same 80×24 **differential** terminal renderer (`term.c`),
so only changed cells are sent each frame and it plays smoothly over a serial
line. This port is a clean C reimplementation of a Windows-console C++ original
(`GameCatchum`); the maze and the ghost decision-point ("node") table are taken
straight from that game's data.

```
   +---------+ + +---------+
   |...........|...........|      V A X   C A T C H U M
   |.+--+.+--+.|.+--+.+--+.|
   |.|  |.|  |.|.|  |.|  |.|
   |.+--+.+--+.|.+--+.+--+.|      Score : 0
   |...........|...........|      Dots  : 206
   |.----.|.---+---.|.----.|      Lives : 3
   |.....A|....|....|A.....|      Speed : 2/5
   +----+.+--- | ---+.+----+
        |.|    C    |.|
   -----+.| +-----+ |.+-----      Arrows / WASD  move
         .. |     | ..            + / -          speed
   -----+.| +-----+ |.+-----      P              pause
   ...
```

## Building on OpenVMS/VAX

You need DEC C / Compaq C / VSI C. From the `[.VAXCATCHUM]` directory:

```
$ @BUILD
```

This produces `CATCHUM.EXE` (the game) and `CATCONF.EXE` (the configurator).

## Installing (VMSINSTAL kit)

To distribute the built game as a proper OpenVMS kit, [kit/](kit/) packages the
images into a classic VMSINSTAL saveset:

```
$ @BUILD                 ! build the images first
$ SET DEFAULT [.KIT]
$ @MAKE_KIT              ! produces CATCHUM010.A
$ @SYS$UPDATE:VMSINSTAL CATCHUM010 disk:[...VAXCATCHUM.KIT]
```

It installs the images into `SYS$SYSTEM:` and the command definitions into
`SYS$LIBRARY:CATCHUM_SYMBOLS.COM`. See [kit/README.md](kit/README.md) for details.

Run the configurator once to describe your terminal (it writes `CATCHUM.DAT`);
then play:

```
$ RUN CATCONF        ! first time only
$ RUN CATCHUM
```

If `CATCHUM.DAT` is missing, `CATCHUM` runs with VT100 defaults, so on a
VT-series terminal you can skip `CATCONF`.

## Controls (defaults)

```
  Arrow keys or WASD    move (Pac-Man style: keep going until you turn or hit a wall)
  + / -                 faster / slower
  P                     pause  (P, SPACE or RETURN resumes)
  Q                     quit to the menu (again at the menu to exit)
```

## Developing on Unix

The game logic builds and runs on a modern Unix box using the POSIX platform
backend (handy for testing before copying to the VAX):

```
$ make        # builds ./catchum and ./catconf
$ make run
```

## Source layout

| File            | Purpose |
|-----------------|---------|
| `src/game.c`    | Player movement, ghost AI, scoring, lives, menus, main loop. |
| `src/maze.c`    | The maze layout and ghost decision-node table (generated data). |
| `src/catchum.h` | Shared types, tuning constants, and the terminal-config record. |
| `src/term.c/.h` | 80×24 differential terminal renderer (shared with VAX Ladder). |
| `src/config.c`  | `CATCHUM.DAT` load/save and the built-in terminal presets. |
| `src/catconf.c` | The configuration program. |
| `src/plat.h`, `src/plat_vms.c`, `src/plat_posix.c` | Platform layer (VMS `$QIO`/`LIB$WAIT`; POSIX for dev). |

## Notes on faithfulness

- The maze, the four ghost spawn points and their starting directions, the
  node/intersection table, and the `C`/`c` muncher all come from the original.
- Fixes over the reference: dots are **consumed** when eaten (the original
  re-scored the same tile), and ghosts move **one** cell per tick (the original
  double-stepped them at nodes).
- Additions the original lacked but Pac-Man expects: **power pellets** (four
  `O`s in the corners) that make ghosts edible for a while, with an escalating
  eat bonus; and **working side tunnels** — the `P` portals now wrap you around
  to the opposite edge (the reference drew them blank and treated them as
  walls). Ghosts use the tunnels too, and move at half speed while frightened.
- **Endless levels:** clearing the maze refills it and advances the level,
  keeping your score and lives. Each level speeds the whole game up (to a floor)
  and shortens how long a power pellet keeps ghosts edible. The original just
  ended at a fixed score.

## License

Copyright (C) 2026 Joe (n9tax). GNU General Public License v3 or later.
The original *Catchum* concept is a Pac-Man-style game from the CP/M / early-PC
era; this is an independent reimplementation.
