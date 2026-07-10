// title.h — title / pause / game-over overlays.

#pragma once

#include <stdint.h>

void title_draw(void);
void title_animate(uint32_t dt_ms);   // blink prompt
void title_refresh_prompt(void);      // rerender after mute state changes

void pause_draw(void);
void gameover_draw(int score, int lines);
