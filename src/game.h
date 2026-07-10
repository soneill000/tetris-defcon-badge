// game.h — Tetris playfield logic and rendering.
//
// State ownership: main.c drives the high-level state machine (title/play/
// pause/gameover). This module owns only the play-state board, piece,
// timers, and score.

#pragma once

#include <stdbool.h>
#include <stdint.h>

void game_reset(void);

// Advance one tick. Returns false when the spawn collides (game over).
// `dt_ms` = elapsed since the previous call.
bool game_tick(uint32_t dt_ms);

// Full repaint of the play area + UI panel. Call once on state entry;
// game_tick() does incremental redraw after that.
void game_draw_full(void);

int  game_score(void);
int  game_lines(void);
int  game_level(void);
