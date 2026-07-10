// audio.h — piezo (GPIO 9) driven by LEDC PWM.
// A background task plays the Korobeiniki melody in a loop while music is on.

#pragma once

#include <stdint.h>
#include <stdbool.h>

void audio_init(void);

// Music (background melody task) — start/stop.
void audio_music_start(void);
void audio_music_stop(void);
bool audio_music_playing(void);

// Persistent user mute — survives state transitions. When muted, the music
// task suppresses tone output even if audio_music_start() is active.
void audio_mute_toggle(void);
bool audio_is_muted(void);

// Fire-and-forget SFX (blocks the caller for `ms`). Use for short beeps
// like "line clear" or "lock". Interrupts current music tone briefly.
void audio_sfx(int freq_hz, int ms);
