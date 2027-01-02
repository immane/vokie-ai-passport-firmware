#pragma once

#include "esp_err.h"

// Short 16 kHz mono cues generated on the audio worker. The worker must own
// the codec stream and serialize playback with capture; callers may switch
// the cues off without touching the stream.
typedef enum {
    SOUND_EFFECT_RECORD_START = 0,
    SOUND_EFFECT_RECORD_END,
} sound_effect_t;

// Audio worker only. Plays a short tone, drains the DMA/RX path so the cue
// does not leak into captured audio, and always leaves the speaker muted.
// Returns the first audio I/O error, ESP_ERR_INVALID_ARG for an unknown cue.
esp_err_t sound_effect_play(sound_effect_t effect);
