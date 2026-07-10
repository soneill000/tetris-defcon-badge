// game.c — Tetris playfield: board, active piece, gravity, line clears,
// scoring, and the right-hand UI (NEXT/SCORE/LINES/LEVEL).
//
// Rendering: piece movement erases the previous 4 cells and paints the new
// four (paint_piece). Line clears repaint the whole 10x20 field, which is
// fast enough on the badge SPI. Nothing else runs a full-screen blit.

#include "game.h"
#include "hw.h"
#include "palette.h"
#include "display.h"
#include "input.h"
#include "audio.h"
#include "pieces.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "esp_random.h"

// --- Board ---
// 0 = empty. 1 = filled (we don't need to remember piece color for GB style).
static uint8_t s_board[GRID_H][GRID_W];

// --- Active piece ---
static piece_type_t s_cur, s_next;
static int s_rot, s_px, s_py;

// --- Timers & scoring ---
static uint32_t s_fall_accum;
static uint32_t s_das_accum;
static int      s_das_dir;         // -1, 0, +1 (horizontal auto-repeat)
static int      s_score, s_lines, s_level;
static int      s_last_type = -1;   // for simple bias-avoid randomizer

// --- DAS timings (ms) ---
#define DAS_DELAY   180
#define DAS_REPEAT   60
#define SOFT_DROP_MS 40

// --- Level gravity (ms per row) ---
static int level_ms(int lvl)
{
    static const int T[20] = {
        800, 717, 633, 550, 467, 383, 300, 217, 133, 100,
         83,  83,  83,  67,  67,  67,  50,  50,  50,  33,
    };
    if (lvl < 0)  return T[0];
    if (lvl > 19) return 33;
    return T[lvl];
}

// --- RNG ---
static piece_type_t random_piece(void)
{
    piece_type_t t;
    // Re-roll once if same as previous (bias-avoid, à la NES).
    for (int i = 0; i < 2; i++) {
        t = (piece_type_t)(esp_random() % PC_COUNT);
        if ((int)t != s_last_type) break;
    }
    s_last_type = (int)t;
    return t;
}

// --- Collision ---
static bool collides(piece_type_t t, int rot, int px, int py)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (!piece_cell(t, rot, col, row)) continue;
            int bx = px + col, by = py + row;
            if (bx < 0 || bx >= GRID_W || by >= GRID_H) return true;
            if (by < 0) continue;
            if (s_board[by][bx]) return true;
        }
    }
    return false;
}

// --- Cell rendering ---

static void draw_cell(int gx, int gy, bool filled)
{
    int x = PLAY_X + gx * CELL_PX;
    int y = PLAY_Y + gy * CELL_PX;
    if (!filled) {
        display_fill_rect(x, y, CELL_PX, CELL_PX, COLOR_BG);
        // Faint grid guide.
        display_fill_rect(x, y + CELL_PX - 1, CELL_PX, 1, COLOR_GRID);
        display_fill_rect(x + CELL_PX - 1, y, 1, CELL_PX, COLOR_GRID);
    } else {
        // Beveled Game Boy block: outline + fill + inner highlight.
        display_fill_rect(x, y, CELL_PX, CELL_PX, COLOR_OUTLINE);
        display_fill_rect(x + 1, y + 1, CELL_PX - 2, CELL_PX - 2, COLOR_BLOCK);
        display_fill_rect(x + 2, y + 2, CELL_PX - 5, 1, COLOR_GRID);
        display_fill_rect(x + 2, y + 2, 1, CELL_PX - 5, COLOR_GRID);
    }
}

// Draw the currently active piece (or erase it: pass filled=false).
static void paint_piece(piece_type_t t, int rot, int px, int py, bool filled)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (!piece_cell(t, rot, col, row)) continue;
            int gx = px + col, gy = py + row;
            if (gx < 0 || gx >= GRID_W || gy < 0 || gy >= GRID_H) continue;
            // When erasing, restore the board cell underneath.
            bool as_filled = filled ? true : (s_board[gy][gx] != 0);
            draw_cell(gx, gy, as_filled);
        }
    }
}

// --- Locking + line clears ---

static void lock_piece(void)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (!piece_cell(s_cur, s_rot, col, row)) continue;
            int gx = s_px + col, gy = s_py + row;
            if (gy < 0 || gy >= GRID_H || gx < 0 || gx >= GRID_W) continue;
            s_board[gy][gx] = 1;
        }
    }
    audio_sfx(1200, 20);   // soft click on lock
}

static int clear_lines(void)
{
    int cleared = 0;
    for (int y = GRID_H - 1; y >= 0; ) {
        int full = 1;
        for (int x = 0; x < GRID_W; x++) if (!s_board[y][x]) { full = 0; break; }
        if (!full) { y--; continue; }
        // Shift everything above down by 1.
        for (int yy = y; yy > 0; yy--)
            memcpy(s_board[yy], s_board[yy - 1], GRID_W);
        memset(s_board[0], 0, GRID_W);
        cleared++;
        // Re-check same row (which is now the row that was above).
    }
    if (cleared) {
        static const int SCORES[5] = { 0, 40, 100, 300, 1200 };
        s_score += SCORES[cleared] * (s_level + 1);
        s_lines += cleared;
        s_level = s_lines / 10;
        // Jingle: 3 quick ascending tones.
        audio_sfx(880,  50);
        audio_sfx(1100, 50);
        audio_sfx(1320, 80);
    }
    return cleared;
}

// --- UI panel ---

static void draw_next_preview(void)
{
    int px = UI_X + 8, py = 28;
    display_text(UI_X, 8, "NEXT", COLOR_TEXT, COLOR_BG, 2);
    // Erase preview area then draw the piece at 8px cells.
    display_fill_rect(px, py, 4 * 8, 4 * 8, COLOR_BG);
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (!piece_cell(s_next, 0, col, row)) continue;
            int x = px + col * 8, y = py + row * 8;
            display_fill_rect(x, y, 8, 8, COLOR_OUTLINE);
            display_fill_rect(x + 1, y + 1, 6, 6, COLOR_BLOCK);
        }
    }
}

static void draw_number(int y, const char *label, int val)
{
    char buf[12];
    snprintf(buf, sizeof(buf), "%d", val);
    display_text(UI_X, y,     label, COLOR_TEXT, COLOR_BG, 2);
    // Clear the numeric row, then write the value.
    display_fill_rect(UI_X, y + 20, UI_W, 16, COLOR_BG);
    display_text(UI_X, y + 20, buf, COLOR_TEXT, COLOR_BG, 2);
}

static void draw_ui_full(void)
{
    display_fill_rect(UI_X, 0, UI_W, SCREEN_H, COLOR_BG);
    draw_next_preview();
    draw_number(72,  "SCORE", s_score);
    draw_number(120, "LINES", s_lines);
    draw_number(168, "LEVEL", s_level);
}

// --- Spawn ---

static bool spawn_next(void)
{
    s_cur = s_next;
    s_next = random_piece();
    s_rot = 0;
    s_px = 3;
    s_py = 0;
    draw_next_preview();
    if (collides(s_cur, s_rot, s_px, s_py)) return false;
    paint_piece(s_cur, s_rot, s_px, s_py, true);
    return true;
}

// --- Public API ---

void game_reset(void)
{
    memset(s_board,  0, sizeof(s_board));
    s_score = s_lines = s_level = 0;
    s_fall_accum = 0;
    s_das_accum = 0;
    s_das_dir = 0;
    s_last_type = -1;
    s_next = random_piece();
    s_cur  = random_piece();
    s_rot = 0;
    s_px = 3;
    s_py = 0;
}

int game_score(void) { return s_score; }
int game_lines(void) { return s_lines; }
int game_level(void) { return s_level; }

static void redraw_board(void)
{
    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            draw_cell(x, y, s_board[y][x] != 0);
}

void game_draw_full(void)
{
    // Clean slate — the title screen paints outside the play/UI regions,
    // so we can't rely on those partial redraws to leave the frame clean.
    display_fill_screen(COLOR_BG);
    // Playfield border + interior.
    display_fill_rect(PLAY_X - 2, PLAY_Y - 2,
                      PLAY_W + 4, PLAY_H + 4, COLOR_OUTLINE);
    display_fill_rect(PLAY_X, PLAY_Y, PLAY_W, PLAY_H, COLOR_BG);
    redraw_board();
    draw_ui_full();
    paint_piece(s_cur, s_rot, s_px, s_py, true);
}

// --- Input & movement helpers ---

static bool try_move(int dx, int dy)
{
    if (collides(s_cur, s_rot, s_px + dx, s_py + dy)) return false;
    paint_piece(s_cur, s_rot, s_px, s_py, false);
    s_px += dx; s_py += dy;
    paint_piece(s_cur, s_rot, s_px, s_py, true);
    return true;
}

static bool try_rotate(void)
{
    int nr = (s_rot + 1) & 3;
    // Simple wall-kick: try center, +/-1 x, +/-2 x (helps I-piece).
    const int kicks[] = { 0, -1, +1, -2, +2 };
    for (unsigned i = 0; i < sizeof(kicks)/sizeof(kicks[0]); i++) {
        if (!collides(s_cur, nr, s_px + kicks[i], s_py)) {
            paint_piece(s_cur, s_rot, s_px, s_py, false);
            s_rot = nr;
            s_px += kicks[i];
            paint_piece(s_cur, s_rot, s_px, s_py, true);
            return true;
        }
    }
    return false;
}

static void hard_drop(void)
{
    int cells = 0;
    paint_piece(s_cur, s_rot, s_px, s_py, false);   // erase once
    while (!collides(s_cur, s_rot, s_px, s_py + 1)) {
        s_py++;
        cells++;
    }
    paint_piece(s_cur, s_rot, s_px, s_py, true);    // draw at final position
    s_score += 2 * cells;
    audio_sfx(400, 30);
}

// --- Main tick ---

bool game_tick(uint32_t dt_ms)
{
    // Horizontal input (DAS).
    int dir = 0;
    if (input_held(BTN_LEFT))  dir = -1;
    if (input_held(BTN_RIGHT)) dir = +1;
    if (input_pressed(BTN_LEFT) || input_pressed(BTN_RIGHT)) {
        try_move(dir, 0);
        s_das_dir = dir;
        s_das_accum = 0;
    } else if (dir && dir == s_das_dir) {
        s_das_accum += dt_ms;
        uint32_t threshold = DAS_DELAY;
        while (s_das_accum >= threshold) {
            if (!try_move(dir, 0)) break;
            s_das_accum -= threshold;
            threshold = DAS_REPEAT;
        }
    } else {
        s_das_dir = 0;
        s_das_accum = 0;
    }

    // Rotation: UP or A rotates CW.
    if (input_pressed(BTN_UP) || input_pressed(BTN_A)) try_rotate();

    // Hard drop: B.
    if (input_pressed(BTN_B)) {
        hard_drop();
        // Force immediate lock below.
        s_fall_accum = 1 << 30;
    }

    // Gravity (or soft drop).
    int fall_interval = level_ms(s_level);
    if (input_held(BTN_DOWN) && fall_interval > SOFT_DROP_MS) {
        fall_interval = SOFT_DROP_MS;
    }
    s_fall_accum += dt_ms;
    while ((int)s_fall_accum >= fall_interval) {
        s_fall_accum -= fall_interval;
        if (!try_move(0, 1)) {
            // Can't fall — lock and spawn next.
            lock_piece();
            int cleared = clear_lines();
            if (cleared) {
                redraw_board();
                draw_number(72,  "SCORE", s_score);
                draw_number(120, "LINES", s_lines);
                draw_number(168, "LEVEL", s_level);
            }
            if (!spawn_next()) return false;   // game over
            s_fall_accum = 0;
            break;
        }
        if (input_held(BTN_DOWN)) s_score += 1;   // soft-drop bonus
    }
    return true;
}
