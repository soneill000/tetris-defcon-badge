// input.h — 7-button reader with software debounce and edge detection.
// Poll input_scan() once per game tick; then query pressed/held/released.

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    BTN_LEFT = 0,
    BTN_UP,
    BTN_DOWN,
    BTN_RIGHT,
    BTN_B,
    BTN_A,
    BTN_BOOT,
    BTN_COUNT,
} btn_t;

void input_init(void);
void input_scan(void);   // sample and update edge state

bool input_pressed(btn_t b);    // rising edge (this scan)
bool input_held(btn_t b);       // steady-state
bool input_released(btn_t b);   // falling edge (this scan)

// Milliseconds the button has been continuously held (0 if not held).
uint32_t input_hold_ms(btn_t b);
