#include "sound_effects.h"
#include "bsp_audio.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static unsigned sets, writes, reads;
static uint8_t volumes[8];
static unsigned fail_write, fail_read;
static int16_t first_chunk[320], second_chunk[320];
static unsigned nonzero_samples;
static bool capture_chunks;

void bsp_audio_set_volume(uint8_t percent)
{
    if (sets < sizeof(volumes)) volumes[sets] = percent;
    ++sets;
}

esp_err_t bsp_audio_write(const void *pcm, size_t bytes)
{
    assert(bytes == sizeof(first_chunk));
    assert(volumes[sets - 1] == 45);
    if (++writes == fail_write) return ESP_FAIL;
    const int16_t *samples = pcm;
    unsigned nonzero = 0;
    for (size_t i = 0; i < 320; ++i) {
        if (samples[i] != 0) ++nonzero;
        assert(samples[i] >= -12000 && samples[i] <= 12000);
    }
    assert(nonzero > 0);
    if (capture_chunks) {
        int16_t *dst = writes == 1 ? first_chunk : second_chunk;
        memcpy(dst, pcm, bytes);
    }
    nonzero_samples += nonzero;
    return ESP_OK;
}

esp_err_t bsp_audio_read(void *pcm, size_t bytes)
{
    assert(bytes == sizeof(first_chunk));
    assert(volumes[sets - 1] == 45);
    if (++reads == fail_read) return ESP_FAIL;
    memset(pcm, 0x11, bytes);
    return ESP_OK;
}

static void reset(void)
{
    sets = writes = reads = nonzero_samples = 0;
    fail_write = fail_read = 0;
    capture_chunks = false;
    memset(volumes, 0, sizeof(volumes));
    memset(first_chunk, 0, sizeof(first_chunk));
    memset(second_chunk, 0, sizeof(second_chunk));
}

int main(void)
{
    reset();
    assert(sound_effect_play(SOUND_EFFECT_RECORD_START) == ESP_OK);
    assert(writes == 2 && reads == 6 && sets == 3);
    assert(volumes[0] == 0 && volumes[1] == 45 && volumes[2] == 0);
    assert(nonzero_samples > 100);

    reset();
    capture_chunks = true;
    assert(sound_effect_play(SOUND_EFFECT_RECORD_START) == ESP_OK);
    int16_t start_chunk[320];
    memcpy(start_chunk, first_chunk, sizeof(start_chunk));
    reset();
    capture_chunks = true;
    assert(sound_effect_play(SOUND_EFFECT_RECORD_END) == ESP_OK);
    assert(memcmp(start_chunk, first_chunk, sizeof(start_chunk)) != 0);
    assert(writes == 2 && reads == 6 && volumes[2] == 0);

    // Failures always mute the speaker and stop further I/O.
    reset();
    fail_write = 2;
    assert(sound_effect_play(SOUND_EFFECT_RECORD_START) == ESP_FAIL);
    assert(writes == 2 && reads == 0 && sets == 3 && volumes[2] == 0);

    reset();
    fail_read = 3;
    assert(sound_effect_play(SOUND_EFFECT_RECORD_END) == ESP_FAIL);
    assert(writes == 2 && reads == 3 && sets == 3 && volumes[2] == 0);

    reset();
    assert(sound_effect_play((sound_effect_t)99) == ESP_ERR_INVALID_ARG);
    assert(writes == 0 && reads == 0 && sets == 0);
    puts("Sound effect cue tests: PASS");
    return 0;
}
