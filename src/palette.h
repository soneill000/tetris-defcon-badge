// palette.h — Game Boy DMG 4-shade palette in RGB565.
// Iconic "pea-soup" green of the original 1989 Game Boy Tetris.

#pragma once

#include <stdint.h>

// Native RGB565 (little-endian in memory); SPI driver byte-swaps on send.
// Source hex: DMG LCD colors.
//   0x9BBC0F lightest (background)
//   0x8BAC0F light    (grid lines, block highlight)
//   0x306230 dark     (block fill, dim text)
//   0x0F380F darkest  (outlines, main text)
#define GB_LIGHTEST   0x9DE1
#define GB_LIGHT      0x8D61
#define GB_DARK       0x3306
#define GB_DARKEST    0x09C1

// Semantic aliases used throughout the game.
#define COLOR_BG       GB_LIGHTEST
#define COLOR_GRID     GB_LIGHT
#define COLOR_BLOCK    GB_DARK
#define COLOR_OUTLINE  GB_DARKEST
#define COLOR_TEXT     GB_DARKEST
#define COLOR_DIM      GB_DARK
#define COLOR_DARK     GB_DARK
