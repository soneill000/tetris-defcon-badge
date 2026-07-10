// main.c — top-level state machine for the badge Tetris.
//
// States: TITLE → PLAY ⇄ PAUSED, and PLAY → GAME_OVER → TITLE.
//   A       start / restart
//   BOOT    pause toggle in-game
//   D-pad   move / rotate / soft-drop
//   B       hard drop
//   UP/A    rotate CW
//
// We tick input + game at ~10 ms so that DAS and gravity math stay smooth.

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#include "hw.h"
#include "display.h"
#include "input.h"
#include "audio.h"
#include "game.h"
#include "title.h"

typedef enum { ST_TITLE, ST_PLAY, ST_PAUSED, ST_GAMEOVER } st_t;

static void enter_title(void)
{
    title_draw();
    audio_music_start();
}

static void enter_play(void)
{
    game_reset();
    game_draw_full();
    audio_music_start();
}

static void enter_pause(void)
{
    pause_draw();
    audio_music_stop();
}

static void exit_pause(void)
{
    // The play field is still on screen underneath — repaint to clear
    // the pause box.
    game_draw_full();
    audio_music_start();
}

static void enter_gameover(void)
{
    audio_music_stop();
    audio_sfx(300, 200);
    audio_sfx(200, 300);
    audio_sfx(150, 400);
    gameover_draw(game_score(), game_lines());
}

void app_main(void)
{
    // Heartbeat LED (nice sanity check that the app is running).
    gpio_reset_pin(PIN_LED);
    gpio_set_direction(PIN_LED, GPIO_MODE_OUTPUT);

    printf("tetris booting...\n");

    display_init();
    input_init();
    audio_init();

    st_t st = ST_TITLE;
    enter_title();

    uint64_t last_us = esp_timer_get_time();
    uint32_t hb_accum = 0;
    int led = 0;

    while (1) {
        uint64_t now = esp_timer_get_time();
        uint32_t dt = (uint32_t)((now - last_us) / 1000);
        last_us = now;
        if (dt > 100) dt = 100;   // clamp on very long stalls

        input_scan();

        switch (st) {
        case ST_TITLE:
            title_animate(dt);
            if (input_pressed(BTN_B)) {
                audio_mute_toggle();
                title_refresh_prompt();
            }
            if (input_pressed(BTN_A) || input_pressed(BTN_BOOT)) {
                st = ST_PLAY;
                enter_play();
            }
            break;

        case ST_PLAY:
            if (input_pressed(BTN_BOOT)) {
                st = ST_PAUSED;
                enter_pause();
                break;
            }
            if (!game_tick(dt)) {
                st = ST_GAMEOVER;
                enter_gameover();
            }
            break;

        case ST_PAUSED:
            if (input_pressed(BTN_BOOT) || input_pressed(BTN_A)) {
                st = ST_PLAY;
                exit_pause();
            }
            break;

        case ST_GAMEOVER:
            if (input_pressed(BTN_A) || input_pressed(BTN_BOOT)) {
                st = ST_TITLE;
                enter_title();
            }
            break;
        }

        // Heartbeat on LED.
        hb_accum += dt;
        if (hb_accum >= 500) {
            hb_accum = 0;
            gpio_set_level(PIN_LED, led ^= 1);
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
