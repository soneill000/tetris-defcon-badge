// melody.h — Korobeiniki (Russian folk tune, 1861, public domain).
// A-theme melody transcribed for monophonic piezo playback. Approximately
// 32 seconds per loop at 120 BPM.
//
// Encoding: {frequency_hz, duration_ms}. freq=0 means rest.
// All notes get a short (~30 ms) silence at the tail for articulation,
// applied by audio.c — the ms field here is the full note duration.

#pragma once

#include <stdint.h>

typedef struct { uint16_t hz; uint16_t ms; } note_t;

#define TET_Q   400   // quarter note   (150 BPM)
#define TET_E   200   // eighth
#define TET_QD  600   // dotted quarter
#define TET_H   800   // half
#define TET_HD 1200   // dotted half

// Frequencies (equal-temperament, A4 = 440 Hz).
#define N_A3   220
#define N_B3   247
#define N_C4   262
#define N_D4   294
#define N_E4   330
#define N_F4   349
#define N_G4   392
#define N_GS4  415
#define N_A4   440
#define N_B4   494
#define N_C5   523
#define N_D5   587
#define N_E5   659
#define N_F5   698
#define N_G5   784
#define N_GS5  831
#define N_A5   880

static const note_t KOROBEINIKI[] = {
    // --- Phrase A (bars 1-8) ---
    {N_E5, TET_Q},  {N_B4, TET_E},  {N_C5, TET_E},
    {N_D5, TET_Q},  {N_C5, TET_E},  {N_B4, TET_E},
    {N_A4, TET_Q},  {N_A4, TET_E},  {N_C5, TET_E},
    {N_E5, TET_Q},  {N_D5, TET_E},  {N_C5, TET_E},
    {N_B4, TET_QD}, {N_C5, TET_E},
    {N_D5, TET_Q},  {N_E5, TET_Q},
    {N_C5, TET_Q},  {N_A4, TET_Q},
    {N_A4, TET_Q},  {0,    TET_Q},

    {N_D5, TET_QD}, {N_F5, TET_E},
    {N_A5, TET_Q},  {N_G5, TET_E},  {N_F5, TET_E},
    {N_E5, TET_QD}, {N_C5, TET_E},
    {N_E5, TET_Q},  {N_D5, TET_E},  {N_C5, TET_E},
    {N_B4, TET_Q},  {N_B4, TET_E},  {N_C5, TET_E},
    {N_D5, TET_Q},  {N_E5, TET_Q},
    {N_C5, TET_Q},  {N_A4, TET_Q},
    {N_A4, TET_Q},  {0,    TET_Q},

    // --- Phrase B (bars 9-16): open octaves, lower and sparser ---
    {N_E5, TET_H},  {N_C5, TET_H},
    {N_D5, TET_H},  {N_B4, TET_H},
    {N_C5, TET_H},  {N_A4, TET_H},
    {N_GS4,TET_H},  {N_B4, TET_Q},  {0, TET_Q},

    {N_E5, TET_H},  {N_C5, TET_H},
    {N_D5, TET_H},  {N_B4, TET_H},
    {N_C5, TET_Q},  {N_E5, TET_Q},
    {N_A5, TET_Q},  {0,    TET_Q},
    {N_GS5,TET_H},  {0,    TET_H},
};
#define KOROBEINIKI_N (sizeof(KOROBEINIKI)/sizeof(KOROBEINIKI[0]))
