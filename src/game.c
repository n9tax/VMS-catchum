/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 Joe <joe@n9tax.com> */
/*
 * game.c - VAX Catchum: a Pac-Man-style maze game for OpenVMS/VAX.
 *
 * A C reimplementation of the "Catchum" clone (a Windows-console C++ program):
 * eat every dot in the maze while four ghosts roam it, picking random
 * non-reversing directions at intersection "nodes" and turning at walls.
 * Touch a ghost and you lose a life; clear the maze to win.
 *
 * Rendering goes through the same 80x24 differential terminal renderer
 * (term.c) and platform layer (plat.h) as VAX Ladder, so this file is
 * portable C and this game plays smoothly over a serial terminal.
 */
#include "catchum.h"
#include "term.h"
#include "plat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Directions: 0=UP 1=RIGHT 2=DOWN 3=LEFT (index into DX/DY). */
enum { DIR_UP = 0, DIR_RIGHT = 1, DIR_DOWN = 2, DIR_LEFT = 3, DIR_NONE = -1 };
static const int DX[4] = {  0,  1,  0, -1 };
static const int DY[4] = { -1,  0,  1,  0 };

enum { A_NONE = 0, A_UP, A_DOWN, A_LEFT, A_RIGHT, A_QUIT, A_PAUSE,
       A_RESUME, A_FASTER, A_SLOWER };

typedef struct { int x, y, dir; } Ghost;

typedef struct {
    char grid[MAZE_ROWS][MAZE_COLS + 1];  /* live, mutable maze              */
    int  dots;                            /* remaining dots                  */
    int  px, py, pdir, pwant, panim;      /* player                          */
    Ghost ghosts[NUM_GHOSTS];
    int  score;
    int  lives;
    int  speed;                           /* PLAY_SPEED_MS index             */
    int  paused;
} Game;

static Config cfg;

/* ---- Maze queries ------------------------------------------------------ */

static char tile_at(Game *g, int col, int row)
{
    if (row < 0 || row >= MAZE_ROWS || col < 0 || col >= MAZE_COLS)
        return TILE_CWALL;   /* off-map counts as solid                      */
    return g->grid[row][col];
}

static int passable(Game *g, int col, int row)
{
    char t = tile_at(g, col, row);
    return (t == TILE_EMPTY || t == TILE_DOT);
}

static int is_node(int col, int row)
{
    int i;
    for (i = 0; i < NUM_NODES; i++)
        if (NODES[i].row == row && NODES[i].col == col) return 1;
    return 0;
}

/* ---- Rendering --------------------------------------------------------- */

static char tile_glyph(char t)
{
    switch (t) {
    case TILE_DOT:   return '.';
    case TILE_HWALL: return '-';
    case TILE_VWALL: return '|';
    case TILE_CWALL: return '+';
    default:         return ' ';   /* EMPTY, WARP */
    }
}

static char player_glyph(Game *g)
{
    /* Closed mouth on alternate frames; open mouth faces the move direction. */
    if (g->panim & 1) return 'c';
    switch (g->pdir) {
    case DIR_LEFT:  return '{';
    case DIR_UP:    return 'U';
    case DIR_DOWN:  return 'n';
    default:        return 'C';   /* right / none */
    }
}

static void draw_game(Game *g)
{
    int r, c, i;
    char buf[48];

    term_clear();

    for (r = 0; r < MAZE_ROWS; r++)
        for (c = 0; c < MAZE_COLS; c++)
            term_put(MAZE_OX + c, MAZE_OY + r, tile_glyph(g->grid[r][c]));

    for (i = 0; i < NUM_GHOSTS; i++)
        term_put(MAZE_OX + g->ghosts[i].x, MAZE_OY + g->ghosts[i].y, 'A');

    term_put(MAZE_OX + g->px, MAZE_OY + g->py, player_glyph(g));

    /* Score panel to the right of the maze */
    term_puts(PANEL_X, 1,  "V A X   C A T C H U M");
    sprintf(buf, "Score : %d", g->score);   term_puts(PANEL_X, 4, buf);
    sprintf(buf, "Dots  : %d", g->dots);    term_puts(PANEL_X, 5, buf);
    sprintf(buf, "Lives : %d", g->lives);   term_puts(PANEL_X, 6, buf);
    sprintf(buf, "Speed : %d/%d", g->speed + 1, NUM_PLAY_SPEEDS);
    term_puts(PANEL_X, 7, buf);

    term_puts(PANEL_X, 10, "Arrows / WASD  move");
    term_puts(PANEL_X, 11, "+ / -          speed");
    term_puts(PANEL_X, 12, "P              pause");
    term_puts(PANEL_X, 13, "Q              quit");

    if (g->paused)
        term_puts(PANEL_X, 16, "** PAUSED **");
}

/* ---- Level setup ------------------------------------------------------- */

static void load_maze(Game *g)
{
    int r, c;
    g->dots = 0;
    for (r = 0; r < MAZE_ROWS; r++) {
        memcpy(g->grid[r], MAZE_SRC[r], MAZE_COLS);
        g->grid[r][MAZE_COLS] = '\0';
        for (c = 0; c < MAZE_COLS; c++)
            if (g->grid[r][c] == TILE_DOT) g->dots++;
    }
}

static void reset_positions(Game *g)
{
    static const int gx[NUM_GHOSTS] = { 6, 6, 18, 18 };
    static const int gy[NUM_GHOSTS] = { 9, 13, 9, 13 };
    static const int gd[NUM_GHOSTS] = { DIR_UP, DIR_DOWN, DIR_UP, DIR_DOWN };
    int i;

    g->px = PLAYER_START_X;
    g->py = PLAYER_START_Y;
    g->pdir = DIR_NONE;
    g->pwant = DIR_NONE;
    g->panim = 0;

    for (i = 0; i < NUM_GHOSTS; i++) {
        g->ghosts[i].x = gx[i];
        g->ghosts[i].y = gy[i];
        g->ghosts[i].dir = gd[i];
    }
}

/* ---- Player ------------------------------------------------------------ */

static void player_step(Game *g)
{
    int nx, ny;

    g->panim++;

    /* Turn if the desired direction is open (queued, Pac-Man style). */
    if (g->pwant != DIR_NONE &&
        passable(g, g->px + DX[g->pwant], g->py + DY[g->pwant]))
        g->pdir = g->pwant;

    if (g->pdir == DIR_NONE) return;

    nx = g->px + DX[g->pdir];
    ny = g->py + DY[g->pdir];
    if (!passable(g, nx, ny)) return;          /* blocked: stay             */

    g->px = nx;
    g->py = ny;
    if (g->grid[ny][nx] == TILE_DOT) {
        g->grid[ny][nx] = TILE_EMPTY;
        g->dots--;
        g->score += DOT_SCORE;
    }
}

/* ---- Ghost AI ---------------------------------------------------------- */

/* Turn onto the perpendicular axis when blocked ahead (wall follow); if that
 * fails too (a dead end), reverse. */
static void ghost_turn(Game *g, Ghost *gh)
{
    int a, b;
    if (gh->dir == DIR_UP || gh->dir == DIR_DOWN) { a = DIR_RIGHT; b = DIR_LEFT; }
    else                                          { a = DIR_UP;    b = DIR_DOWN; }

    if (passable(g, gh->x + DX[a], gh->y + DY[a]))      gh->dir = a;
    else if (passable(g, gh->x + DX[b], gh->y + DY[b])) gh->dir = b;
    else gh->dir = (gh->dir + 2) & 3;   /* reverse out of a dead end         */
}

/* At an intersection, choose a random direction that is passable and not a
 * straight reverse (classic ghost behaviour). */
static void ghost_decide(Game *g, Ghost *gh)
{
    int rev = (gh->dir + 2) & 3;
    int allow[4], n = 0, i, pick;

    for (i = 0; i < 4; i++)
        allow[i] = (i != rev) && passable(g, gh->x + DX[i], gh->y + DY[i]);
    for (i = 0; i < 4; i++) n += allow[i];

    if (n == 0) { gh->dir = rev; return; }   /* only way back                */

    pick = rand() % n;
    for (i = 0; i < 4; i++) {
        if (allow[i]) {
            if (pick == 0) { gh->dir = i; return; }
            pick--;
        }
    }
}

static void ghost_step(Game *g, Ghost *gh)
{
    int nx, ny;

    if (is_node(gh->x, gh->y))
        ghost_decide(g, gh);

    nx = gh->x + DX[gh->dir];
    ny = gh->y + DY[gh->dir];
    if (!passable(g, nx, ny)) {
        ghost_turn(g, gh);
        nx = gh->x + DX[gh->dir];
        ny = gh->y + DY[gh->dir];
        if (!passable(g, nx, ny)) return;   /* fully stuck this tick         */
    }
    gh->x = nx;
    gh->y = ny;
}

static int collided(Game *g)
{
    int i;
    for (i = 0; i < NUM_GHOSTS; i++)
        if (g->ghosts[i].x == g->px && g->ghosts[i].y == g->py) return 1;
    return 0;
}

/* ---- Input (same robust cursor-key parser as VAX Ladder) --------------- */

static int esc_state = 0;

static char lc(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

static int map_key(char c)
{
    char k = lc(c);
    if (k == lc(cfg.key_up))    return A_UP;
    if (k == lc(cfg.key_down))  return A_DOWN;
    if (k == lc(cfg.key_left))  return A_LEFT;
    if (k == lc(cfg.key_right)) return A_RIGHT;
    if (k == lc(cfg.key_pause)) return A_PAUSE;
    if (k == lc(cfg.key_quit))  return A_QUIT;
    if (c == cfg.key_faster)    return A_FASTER;
    if (c == cfg.key_slower)    return A_SLOWER;
    if (k == 'w') return A_UP;
    if (k == 's') return A_DOWN;
    if (k == 'a') return A_LEFT;
    if (k == 'd') return A_RIGHT;
    if (c == '\r' || c == '\n' || c == ' ') return A_RESUME;  /* confirm/start */
    return A_NONE;
}

/* Drain all pending input; return the last movement action, and flag the
 * immediate actions through the out-params. */
static int drain_input(int *quit, int *pause_toggle, int *speed_delta,
                       int *resume)
{
    int c, move = A_NONE, a;

    while ((c = plat_getkey()) >= 0) {
        char ch = (char)c;

        if (esc_state == 1) {
            if (ch == '[' || ch == 'O') { esc_state = 2; continue; }
            esc_state = 0;
        } else if (esc_state == 2) {
            esc_state = 0;
            switch (ch) {
            case 'A': move = A_UP;    break;
            case 'B': move = A_DOWN;  break;
            case 'C': move = A_RIGHT; break;
            case 'D': move = A_LEFT;  break;
            default:  break;
            }
            continue;
        }
        if (c == 27)   { esc_state = 1; continue; }
        if (c == 0x9B || c == 0x8F) { esc_state = 2; continue; }
        if (c == '[' || c == 'O')   { esc_state = 2; continue; }

        a = map_key(ch);
        switch (a) {
        case A_QUIT:   *quit = 1; break;
        case A_PAUSE:  *pause_toggle = 1; break;
        case A_RESUME: *resume = 1; break;
        case A_FASTER: (*speed_delta)++; break;
        case A_SLOWER: (*speed_delta)--; break;
        case A_UP: case A_DOWN: case A_LEFT: case A_RIGHT:
            move = a; break;
        default: break;
        }
    }
    return move;
}

static void clamp_speed(Game *g, int delta)
{
    g->speed += delta;
    if (g->speed < 0) g->speed = 0;
    if (g->speed >= NUM_PLAY_SPEEDS) g->speed = NUM_PLAY_SPEEDS - 1;
}

/* ---- Screens ----------------------------------------------------------- */

static void draw_centered(int row, const char *s)
{
    int col = (SCREEN_COLS - (int)strlen(s)) / 2;
    if (col < 0) col = 0;
    term_puts(col, row, s);
}

static void wait_key(void)
{
    while (plat_getkey() >= 0) ;            /* drain */
    for (;;) {
        if (plat_getkey() >= 0) break;
        plat_wait_ms(30);
    }
    while (plat_getkey() >= 0) ;
}

/* Return 1 to start a game, 0 to quit. */
static int main_menu(Game *g)
{
    for (;;) {
        int quit = 0, pause = 0, sd = 0, resume = 0;
        char line[64];

        term_clear();
        draw_centered(2, "V A X   C A T C H U M");
        draw_centered(4, "A Ladder-era Pac-Man, ported to OpenVMS/VAX");
        draw_centered(7,  "Eat every dot ( . ) in the maze.");
        draw_centered(8,  "Dodge the four ghosts ( A ).");
        draw_centered(9,  "Clear the maze to win; a touch costs a life.");
        draw_centered(12, "Arrows or WASD to move   +/- speed   P pause   Q quit");
        sprintf(line, "Speed: %d of %d", g->speed + 1, NUM_PLAY_SPEEDS);
        draw_centered(14, line);
        draw_centered(17, "Press SPACE or RETURN to start");
        draw_centered(18, "Press Q to quit");
        draw_centered(22, cfg.term_name);
        term_refresh();

        drain_input(&quit, &pause, &sd, &resume);
        if (quit) return 0;
        if (sd) clamp_speed(g, sd > 0 ? 1 : -1);
        if (resume) return 1;              /* SPACE / RETURN starts the game */
        plat_wait_ms(40);
    }
}

static void flash_message(Game *g, const char *msg)
{
    int i;
    for (i = 0; i < 6; i++) {
        draw_game(g);
        if (i & 1) draw_centered(SCREEN_ROWS - 1, msg);
        term_refresh();
        term_bell();
        plat_wait_ms(180);
    }
}

/* ---- One game ---------------------------------------------------------- */

/* Returns 1 win, 0 lose (out of lives), 2 quit-to-menu. */
static int play(Game *g)
{
    g->score = 0;
    g->lives = INITIAL_LIVES;
    load_maze(g);
    reset_positions(g);
    g->paused = 0;

    draw_game(g);
    term_refresh();
    plat_wait_ms(400);

    for (;;) {
        int quit = 0, pause_toggle = 0, speed_delta = 0, resume = 0;
        int action, i;

        action = drain_input(&quit, &pause_toggle, &speed_delta, &resume);
        if (quit) return 2;
        if (speed_delta) clamp_speed(g, speed_delta > 0 ? 1 : -1);

        if (g->paused) {
            if (pause_toggle || resume) g->paused = 0;
            draw_game(g); term_refresh(); plat_wait_ms(60);
            continue;
        } else if (pause_toggle) {
            g->paused = 1;
            draw_game(g); term_refresh(); plat_wait_ms(60);
            continue;
        }

        switch (action) {
        case A_UP:    g->pwant = DIR_UP;    break;
        case A_DOWN:  g->pwant = DIR_DOWN;  break;
        case A_LEFT:  g->pwant = DIR_LEFT;  break;
        case A_RIGHT: g->pwant = DIR_RIGHT; break;
        default: break;
        }

        player_step(g);

        if (g->dots <= 0) return 1;                 /* maze cleared -> win   */

        if (collided(g)) {                          /* ran into a ghost      */
            g->lives--;
            if (g->lives <= 0) { flash_message(g, "CAUGHT!  Game over."); return 0; }
            flash_message(g, "Caught!");
            reset_positions(g);
            draw_game(g); term_refresh();
            plat_wait_ms(400);
            continue;
        }

        for (i = 0; i < NUM_GHOSTS; i++)
            ghost_step(g, &g->ghosts[i]);

        if (collided(g)) {
            g->lives--;
            if (g->lives <= 0) { flash_message(g, "CAUGHT!  Game over."); return 0; }
            flash_message(g, "Caught!");
            reset_positions(g);
            draw_game(g); term_refresh();
            plat_wait_ms(400);
            continue;
        }

        draw_game(g);
        term_refresh();
        plat_wait_ms(PLAY_SPEED_MS[g->speed]);
    }
}

static void end_screen(Game *g, int win)
{
    char line[48];
    term_clear();
    draw_centered(9, win ? "Y O U   W O N !" : "G A M E   O V E R");
    if (win) draw_centered(11, "You cleared the maze!");
    sprintf(line, "Final score: %d", g->score);
    draw_centered(13, line);
    draw_centered(16, "Press any key to return to the menu");
    term_refresh();
    term_bell();
    wait_key();
}

int main(void)
{
    Game g;

    plat_seed_rng();

    if (config_load(CATCHUM_DAT, &cfg) != 0)
        config_defaults(&cfg);

    if (plat_init() != 0) {
        fprintf(stderr, "Catchum: this program must be run on a terminal.\n");
        return 1;
    }

    term_begin(&cfg);

    memset(&g, 0, sizeof(g));
    g.speed = cfg.start_speed;
    if (g.speed < 0 || g.speed >= NUM_PLAY_SPEEDS) g.speed = START_SPEED;

    while (main_menu(&g)) {
        int r = play(&g);
        if (r == 2) continue;          /* quit to menu */
        end_screen(&g, r == 1);
    }

    term_end();
    plat_shutdown();
    return 0;
}
