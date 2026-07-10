// audio.c — LEDC PWM piezo driver + melody task.
//
// The badge piezo (GPIO 9) resonates at ~4 kHz, so notes below that will
// sound quieter — the low B section of Korobeiniki is intentionally subdued
// on real hardware.

#include "audio.h"
#include "hw.h"
#include "melody.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/ledc.h"

#define TAIL_SILENCE_MS 30   // articulation between notes

static SemaphoreHandle_t s_ledc_mtx;
static volatile bool     s_music_on;
static volatile bool     s_muted;
static TaskHandle_t      s_music_task;

static void tone_on(int freq_hz)
{
    if (freq_hz < 20) { ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
                        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
                        return; }
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);   // 50% of 10-bit
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static void tone_off(void)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static void music_task(void *arg)
{
    (void)arg;
    unsigned i = 0;
    while (1) {
        if (!s_music_on || s_muted) {
            tone_off();
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        const note_t *n = &KOROBEINIKI[i];
        int hold = n->ms > TAIL_SILENCE_MS ? n->ms - TAIL_SILENCE_MS : n->ms;

        xSemaphoreTake(s_ledc_mtx, portMAX_DELAY);
        tone_on(n->hz);
        xSemaphoreGive(s_ledc_mtx);
        vTaskDelay(pdMS_TO_TICKS(hold));

        xSemaphoreTake(s_ledc_mtx, portMAX_DELAY);
        tone_off();
        xSemaphoreGive(s_ledc_mtx);
        vTaskDelay(pdMS_TO_TICKS(TAIL_SILENCE_MS));

        if (++i >= KOROBEINIKI_N) i = 0;
    }
}

void audio_init(void)
{
    ledc_timer_config_t t = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num       = LEDC_TIMER_0,
        .freq_hz         = 4000,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&t);

    ledc_channel_config_t c = {
        .gpio_num   = PIN_BUZZER,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel    = LEDC_CHANNEL_0,
        .timer_sel  = LEDC_TIMER_0,
        .duty       = 0,
        .hpoint     = 0,
    };
    ledc_channel_config(&c);

    s_ledc_mtx = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(music_task, "music", 3072, NULL, 4, &s_music_task, 0);
}

void audio_music_start(void) { s_music_on = true;  }
void audio_music_stop (void) { s_music_on = false; }
bool audio_music_playing(void) { return s_music_on && !s_muted; }

void audio_mute_toggle(void) { s_muted = !s_muted; }
bool audio_is_muted(void)    { return s_muted; }

void audio_sfx(int freq_hz, int ms)
{
    if (s_muted) { vTaskDelay(pdMS_TO_TICKS(ms)); return; }
    // Briefly steal the channel from the music task.
    xSemaphoreTake(s_ledc_mtx, portMAX_DELAY);
    tone_on(freq_hz);
    xSemaphoreGive(s_ledc_mtx);
    vTaskDelay(pdMS_TO_TICKS(ms));
    xSemaphoreTake(s_ledc_mtx, portMAX_DELAY);
    tone_off();
    xSemaphoreGive(s_ledc_mtx);
}
