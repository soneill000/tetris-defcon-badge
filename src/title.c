// title.c — title screen with St. Basil's-inspired cathedral silhouette,
// plus pause and game-over overlays.
//
// The cathedral is drawn procedurally: five domed towers flanking a central
// tent-roof spire. Stylized and blocky to sit inside the four-shade DMG
// palette. Not a copy of any specific commercial art.

#include "title.h"
#include "hw.h"
#include "palette.h"
#include "display.h"
#include "audio.h"

#include <stdio.h>
#include <string.h>

// --- Cathedral drawing ---

static void draw_onion(int cx, int neck_y, int r, uint16_t body, uint16_t outline)
{
    // Bulb: a filled circle for the belly, plus a small triangle above to
    // give the "pointed" onion silhouette.
    display_fill_circle(cx, neck_y - r, r, body);
    // Pointy top on the dome.
    display_fill_triangle_up(cx, neck_y - 2*r, r + 1, r, body);
    // Outline the neck join.
    display_fill_rect(cx - r, neck_y - 1, 2 * r + 1, 1, outline);
    // Spire.
    display_fill_rect(cx - 1, neck_y - 2*r - r - 6, 2, 6, outline);
    // Small cross-bar on spire.
    display_fill_rect(cx - 2, neck_y - 2*r - r - 4, 5, 1, outline);
}

static void draw_tower_body(int cx, int base_y, int top_y, int half_w,
                            uint16_t body, uint16_t outline)
{
    int x = cx - half_w, w = 2 * half_w + 1;
    display_fill_rect(x, top_y, w, base_y - top_y, body);
    // Vertical seams for a chunky "tiled" look.
    display_fill_rect(x, top_y, 1, base_y - top_y, outline);
    display_fill_rect(x + w - 1, top_y, 1, base_y - top_y, outline);
    // A window slit near the top.
    display_fill_rect(cx - 1, top_y + 6, 2, 6, outline);
}

static void draw_tent_spire(int cx, int top_y, int width, int height,
                            uint16_t body, uint16_t outline)
{
    // Tall pointed tent roof.
    display_fill_triangle_up(cx, top_y, width * 2, height, body);
    // Center pole + cross.
    display_fill_rect(cx - 1, top_y - height - 10, 2, 10, outline);
    display_fill_rect(cx - 3, top_y - height - 7, 7, 1, outline);
}

static void draw_ground(int base_y)
{
    // Dark strip for the ground plane.
    display_fill_rect(0, base_y, SCREEN_W, 8, COLOR_DARK);
    display_fill_rect(0, base_y, SCREEN_W, 1, COLOR_OUTLINE);
}

static void draw_cathedral(void)
{
    const int base_y = 210;    // ground line
    const int cx = SCREEN_W / 2;

    // Towers laid out symmetrically around the wider landscape screen.
    // {dx from center, tower half-width, body top y, onion radius}.
    struct { int dx, hw, top_y, r; } towers[] = {
        { -100, 8,  175, 8  },   // outer left, small
        { -64,  10, 155, 11 },   // mid left
        { -30,  12, 130, 13 },   // inner left
        {  30,  12, 130, 13 },   // inner right
        {  64,  10, 155, 11 },   // mid right
        {  100, 8,  175, 8  },   // outer right, small
    };

    draw_ground(base_y);

    // Central tent tower.
    const int c_hw = 14, c_top = 100;
    draw_tower_body(cx, base_y, c_top, c_hw, COLOR_BLOCK, COLOR_OUTLINE);
    draw_tent_spire(cx, c_top, c_hw + 2, 32, COLOR_DARK, COLOR_OUTLINE);
    // Roof band under tent.
    display_fill_rect(cx - c_hw - 2, c_top - 2, 2 * c_hw + 5, 4, COLOR_OUTLINE);

    for (unsigned i = 0; i < sizeof(towers)/sizeof(towers[0]); i++) {
        int tx = cx + towers[i].dx;
        draw_tower_body(tx, base_y, towers[i].top_y, towers[i].hw,
                        COLOR_BLOCK, COLOR_OUTLINE);
        // Roof band under dome.
        display_fill_rect(tx - towers[i].hw - 1, towers[i].top_y - 2,
                          2 * towers[i].hw + 3, 3, COLOR_OUTLINE);
        draw_onion(tx, towers[i].top_y, towers[i].r,
                   COLOR_DARK, COLOR_OUTLINE);
    }
}

// --- Public: title screen ---

static bool s_prompt_visible;
static uint32_t s_blink_accum;

#define TITLE_PROMPT_Y  222
#define TITLE_PROMPT_H  14

static const char *prompt_text(void)
{
    return audio_is_muted() ? "A PLAY  B MUSIC" : "A PLAY  B MUTE";
}

static void render_prompt(uint16_t fg)
{
    // Clear the whole prompt row first — the two strings have different
    // widths, so we can't just overwrite in place.
    display_fill_rect(0, TITLE_PROMPT_Y, SCREEN_W, TITLE_PROMPT_H, COLOR_BG);
    const char *msg = prompt_text();
    int pw = display_text_width(msg, 2);
    display_text((SCREEN_W - pw) / 2, TITLE_PROMPT_Y, msg, fg, COLOR_BG, 2);
}

void title_draw(void)
{
    display_fill_screen(COLOR_BG);

    // Big "TETRIS" title.
    // 6 chars × 5 cols × scale + 6 gutters × scale. scale=6 → 216 wide.
    const int title_scale = 6;
    int tw = display_text_width("TETRIS", title_scale);
    display_text((SCREEN_W - tw) / 2, 4, "TETRIS",
                 COLOR_OUTLINE, COLOR_BG, title_scale);

    draw_cathedral();
    render_prompt(COLOR_OUTLINE);

    s_prompt_visible = true;
    s_blink_accum = 0;
}

void title_animate(uint32_t dt_ms)
{
    s_blink_accum += dt_ms;
    if (s_blink_accum < 600) return;
    s_blink_accum = 0;
    s_prompt_visible = !s_prompt_visible;
    render_prompt(s_prompt_visible ? COLOR_OUTLINE : COLOR_BG);
}

void title_refresh_prompt(void)
{
    render_prompt(COLOR_OUTLINE);
    s_prompt_visible = true;
    s_blink_accum = 0;
}

// --- Pause overlay ---

void pause_draw(void)
{
    // Overlay a centered "PAUSED" box on top of the game.
    int bw = 140, bh = 60;
    int bx = (SCREEN_W - bw) / 2, by = (SCREEN_H - bh) / 2;
    display_fill_rect(bx, by, bw, bh, COLOR_BG);
    display_rect(bx, by, bw, bh, COLOR_OUTLINE);
    display_rect(bx + 2, by + 2, bw - 4, bh - 4, COLOR_OUTLINE);
    int tw = display_text_width("PAUSED", 3);
    display_text(bx + (bw - tw) / 2, by + 18, "PAUSED",
                 COLOR_OUTLINE, COLOR_BG, 3);
}

// --- Game over overlay ---

void gameover_draw(int score, int lines)
{
    int bw = 200, bh = 130;
    int bx = (SCREEN_W - bw) / 2, by = (SCREEN_H - bh) / 2;
    display_fill_rect(bx, by, bw, bh, COLOR_BG);
    display_rect(bx, by, bw, bh, COLOR_OUTLINE);
    display_rect(bx + 2, by + 2, bw - 4, bh - 4, COLOR_OUTLINE);

    int tw = display_text_width("GAME OVER", 2);
    display_text(bx + (bw - tw) / 2, by + 14, "GAME OVER",
                 COLOR_OUTLINE, COLOR_BG, 2);

    char buf[24];
    snprintf(buf, sizeof(buf), "SCORE %d", score);
    tw = display_text_width(buf, 2);
    display_text(bx + (bw - tw) / 2, by + 46, buf, COLOR_OUTLINE, COLOR_BG, 2);

    snprintf(buf, sizeof(buf), "LINES %d", lines);
    tw = display_text_width(buf, 2);
    display_text(bx + (bw - tw) / 2, by + 70, buf, COLOR_OUTLINE, COLOR_BG, 2);

    tw = display_text_width("PRESS A", 2);
    display_text(bx + (bw - tw) / 2, by + 104, "PRESS A",
                 COLOR_OUTLINE, COLOR_BG, 2);
}
