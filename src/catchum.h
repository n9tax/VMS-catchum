/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 Joe <joe@n9tax.com> */
/*
 * catchum.h - shared types, constants, and configuration record for
 *             VAX Catchum, a Pac-Man-style maze game ported to OpenVMS/VAX.
 *
 * It reuses the same platform layer (plat.h) and 80x24 differential terminal
 * renderer (term.c) as VAX Ladder, so the terminal-configuration record and
 * screen constants below mirror that project.
 */
#ifndef CATCHUM_H
#define CATCHUM_H

/* ---- Terminal screen geometry (used by term.c) ------------------------ */
#define SCREEN_COLS   80
#define SCREEN_ROWS   24

/* ---- Maze geometry ---------------------------------------------------- */
#define MAZE_ROWS     23
#define MAZE_COLS     25

/* Where the maze's top-left sits on the 80x24 screen, and where the score
 * panel is drawn (to the right of the maze). */
#define MAZE_OX       3
#define MAZE_OY       0
#define PANEL_X       (MAZE_OX + MAZE_COLS + 4)

/* ---- Maze tile codes (as stored in MAZE_SRC / the live grid) ----------- */
#define TILE_EMPTY    '0'   /* passable, nothing                            */
#define TILE_DOT      '1'   /* passable, worth points, eaten once           */
#define TILE_HWALL    '2'   /* horizontal wall  -> '-'                      */
#define TILE_VWALL    '3'   /* vertical wall    -> '|'                      */
#define TILE_CWALL    '4'   /* corner wall      -> '+'                      */
#define TILE_WARP     'P'   /* wrap-around tunnel portal (passable)         */
#define TILE_POWER    '5'   /* power pellet: eat to make ghosts edible      */

/* ---- Gameplay tuning -------------------------------------------------- */
#define NUM_GHOSTS    4
#define INITIAL_LIVES 3
#define DOT_SCORE     100
#define POWER_SCORE   50    /* eating a power pellet                         */
#define GHOST_EAT_SCORE 200 /* first eaten ghost; doubles per combo          */
#define FRIGHT_TICKS  45    /* base edible time after a pellet (level 1)     */
#define FRIGHT_LEVEL_STEP 6 /* edible time shrinks this much per level       */
#define MIN_FRIGHT_TICKS 12 /* ...but never below this                       */
#define GHOST_RESPAWN_TICKS 10  /* eaten ghost sits at the pen this long     */
#define NUM_POWER     4     /* power pellets placed in the maze              */
#define START_SPEED   1     /* default play-speed index                     */

/* Each cleared maze speeds the whole game up by this much, down to a floor. */
#define LEVEL_SPEEDUP_MS 8
#define MIN_MOVE_MS      40

/* Player spawn and ghost spawns (col,row), from the reference main.cpp. */
#define PLAYER_START_X 12
#define PLAYER_START_Y 9

/* ---- Maze data (maze.c) ----------------------------------------------- */
typedef struct { int row, col; } Node;
#define NUM_NODES 14

extern const char MAZE_SRC[MAZE_ROWS][MAZE_COLS + 1];
extern const Node NODES[NUM_NODES];

/* ---- Play speeds (config.c) ------------------------------------------- */
#define NUM_PLAY_SPEEDS 5
extern const int PLAY_SPEED_MS[NUM_PLAY_SPEEDS];

/* ================= Terminal configuration record ======================= */
/* (Identical in spirit to VAX Ladder's, so LADCONF-style presets work.)   */

enum { CM_ANSI = 0, CM_OFFSET = 1 };
#define CAP_LEN 16

typedef struct {
    char magic[4];          /* "CAT1"                                        */

    char term_name[16];
    int  cm_mode;
    int  cm_row_first;
    int  cm_base;
    int  cm_offset;
    char cm_lead[CAP_LEN];
    char cm_sep[CAP_LEN];
    char cm_term[CAP_LEN];
    char cap_clear[CAP_LEN];
    char cap_curoff[CAP_LEN];
    char cap_curon[CAP_LEN];

    char key_up, key_down, key_left, key_right;
    char key_jump, key_pause, key_quit;      /* key_jump unused in Catchum   */
    char key_faster, key_slower;

    int  sound;
    int  start_speed;
} Config;

int  config_load(const char *path, Config *cfg);
int  config_save(const char *path, const Config *cfg);
void config_defaults(Config *cfg);
int  config_apply_preset(Config *cfg, const char *term_name);
const char *config_preset_name(int index);

#define CATCHUM_DAT "CATCHUM.DAT"

#endif /* CATCHUM_H */
