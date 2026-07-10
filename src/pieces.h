// pieces.h — 7 tetrominoes × 4 rotations, encoded as 16-bit 4x4 bitmaps.
//
// Bit layout: bit 0 = row 0 col 0, bit 15 = row 3 col 3.
// Row-major: low nibble = row 0.
//
// The 4x4 bounding box is used for both collision and rendering, so pieces
// with fewer used rows/cols leave dead space around them. That's fine — we
// spawn near the top of the well anyway.

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef enum { PC_I, PC_O, PC_T, PC_S, PC_Z, PC_L, PC_J, PC_COUNT } piece_type_t;

static const uint16_t PIECES[PC_COUNT][4] = {
    // I
    { 0x00F0, 0x4444, 0x00F0, 0x4444 },
    // O
    { 0x0660, 0x0660, 0x0660, 0x0660 },
    // T
    { 0x0072, 0x0262, 0x0270, 0x0232 },
    // S
    { 0x0036, 0x0231, 0x0036, 0x0231 },
    // Z
    { 0x0063, 0x0132, 0x0063, 0x0132 },
    // L
    { 0x0074, 0x0622, 0x0170, 0x0223 },
    // J
    { 0x0071, 0x0226, 0x0470, 0x0322 },
};

static inline bool piece_cell(piece_type_t t, int rot, int col, int row)
{
    return (PIECES[t][rot & 3] >> (row * 4 + col)) & 1;
}
