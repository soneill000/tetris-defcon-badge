// display.h — ILI9341 driver on the shared SPI bus, portrait 240x320.
// All colors are native RGB565 (little-endian); driver byte-swaps to the wire.

#pragma once

#include <stdint.h>
#include <stdbool.h>

void display_init(void);

// Solid fills.
void display_fill_screen(uint16_t color);
void display_fill_rect(int x, int y, int w, int h, uint16_t color);

// 1-pixel-wide unfilled rectangle outline.
void display_rect(int x, int y, int w, int h, uint16_t color);

// Single pixel.
void display_pixel(int x, int y, uint16_t color);

// Filled circle (integer-radius, midpoint algorithm).
void display_fill_circle(int cx, int cy, int r, uint16_t color);

// Filled upward-pointing triangle (isoceles). Base of width `w` centered on
// `cx`, sitting on baseline y; apex at (cx, y - h).
void display_fill_triangle_up(int cx, int y, int w, int h, uint16_t color);

// Blit a raw RGB565 bitmap (native endian) from SRAM/PSRAM.
void display_blit(int x, int y, int w, int h, const uint16_t *pixels);

// 5x7 text (uppercase + digits + a handful of punctuation).
// `scale` multiplies each source pixel into a scale×scale block.
void display_text(int x, int y, const char *s, uint16_t fg, uint16_t bg, int scale);
int  display_text_width(const char *s, int scale);
