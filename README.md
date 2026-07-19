# VAX Catchum

A port of **Catchum** — a Ladder-era, Pac-Man-style maze game — to
**OpenVMS/VAX**, written in C for real DEC terminals.

Eat every dot ( `.` ) in the maze while four ghosts ( `A` ) chase you. The
ghosts pick a random non-reversing direction at each intersection and turn to
follow the walls between them. Clear the maze to win; touch a ghost and you
lose one of your three lives.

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
- Two deliberate improvements over the reference: dots are **consumed** when
  eaten (the original re-scored the same tile), and ghosts move **one** cell
  per tick (the original double-stepped them at nodes). The win condition is
  "clear the maze," which is ~20,600 points — essentially the original's 20,000
  goal.
- The `P` warp tiles are drawn blank and treated as walls, exactly as the
  reference did (the side tunnels were decorative there). Making them real
  wrap-around tunnels is an easy future enhancement.

## License

Copyright (C) 2026 Joe (n9tax). GNU General Public License v3 or later.
The original *Catchum* concept is a Pac-Man-style game from the CP/M / early-PC
era; this is an independent reimplementation.
