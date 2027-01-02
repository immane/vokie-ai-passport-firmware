#include "sound_effects.h"

#include "bsp_audio.h"
#include <stdint.h>

#define SOUND_CHUNK_SAMPLES 320U
#define SOUND_TONE_CHUNKS 2U
#define SOUND_DRAIN_CHUNKS 6U
#define SOUND_VOLUME 45U
#define SOUND_RAMP_SAMPLES 80U
#define SOUND_SAMPLE_RATE 16000U

// One cycle of a low-amplitude sine at 12000/32767 full scale. A table avoids
// floating-point work in the audio worker and keeps the generated cue tiny.
static const int16_t SINE_TABLE[32] = {
    0, 2341, 4592, 6667, 8485, 9978, 11087, 11769,
    12000, 11769, 11087, 9978, 8485, 6667, 4592, 2341,
    0, -2341, -4592, -6667, -8485, -9978, -11087, -11769,
    -12000, -11769, -11087, -9978, -8485, -6667, -4592, -2341,
};

static void fill_tone(int16_t *chunk, size_t count, uint32_t step,
                      uint32_t *phase, uint32_t start_index, uint32_t total)
{
    for (size_t i = 0; i < count; ++i) {
        const uint32_t index = start_index + (uint32_t)i;
        int32_t sample = SINE_TABLE[(*phase >> 27) & 31U];
        *phase += step;
        uint32_t edge = index < SOUND_RAMP_SAMPLES ? index : SOUND_RAMP_SAMPLES;
        if (total - 1U - index < edge) edge = total - 1U - index;
        if (edge < SOUND_RAMP_SAMPLES) {
            sample = sample * (int32_t)edge / (int32_t)SOUND_RAMP_SAMPLES;
        }
        chunk[i] = (int16_t)sample;
    }
}

esp_err_t sound_effect_play(sound_effect_t effect)
{
    uint32_t frequency;
    if (effect == SOUND_EFFECT_RECORD_START) {
        frequency = 880U;
    } else if (effect == SOUND_EFFECT_RECORD_END) {
        frequency = 620U;
    } else {
        return ESP_ERR_INVALID_ARG;
    }

    const uint32_t step = (uint32_t)(((uint64_t)frequency << 32) / SOUND_SAMPLE_RATE);
    const uint32_t total = SOUND_TONE_CHUNKS * SOUND_CHUNK_SAMPLES;
    int16_t chunk[SOUND_CHUNK_SAMPLES];
    uint32_t phase = 0;
    esp_err_t result = ESP_OK;

    bsp_audio_set_volume(0);
    bsp_audio_set_volume(SOUND_VOLUME);
    for (uint32_t index = 0; index < SOUND_TONE_CHUNKS; ++index) {
        fill_tone(chunk, SOUND_CHUNK_SAMPLES, step, &phase,
                  index * SOUND_CHUNK_SAMPLES, total);
        result = bsp_audio_write(chunk, sizeof(chunk));
        if (result != ESP_OK) break;
    }
    // Reading the microphone keeps the shared full-duplex clock running while
    // the tone leaves DMA and lets us discard the acoustic tail before capture.
    if (result == ESP_OK) {
        for (uint32_t index = 0; index < SOUND_DRAIN_CHUNKS; ++index) {
            result = bsp_audio_read(chunk, sizeof(chunk));
            if (result != ESP_OK) break;
        }
    }
    bsp_audio_set_volume(0);
    return result;
}
