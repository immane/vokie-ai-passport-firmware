#pragma once

#include <stdbool.h>
#include "system_menu.h"

typedef enum {
    UI_STATUS_STARTING = 0,
    UI_STATUS_READY,
    UI_STATUS_RECORDING,
    UI_STATUS_PROCESSING,
    UI_STATUS_SUCCESS,
    UI_STATUS_ERROR,
    UI_STATUS_DISCONNECTED
} ui_status_state_t;

typedef enum {
    UI_STATUS_HINT_NONE = 0,
    UI_STATUS_HINT_VOICE = 1 << 0,
    UI_STATUS_HINT_SEND = 1 << 1,
    UI_STATUS_HINT_MENU = 1 << 2,
    UI_STATUS_HINT_ALL = (1 << 3) - 1,
} ui_status_hint_t;

void ui_status_init(void);
void ui_status_set_state(ui_status_state_t state, const char *message);
// Non-blocking: wake the display and request one hint, or all three hints.
void ui_status_touch(ui_status_hint_t hint);
// Show or hide the persistent auto-send marker and detail notification.
void ui_status_set_auto_send(bool enabled);
// Update the local system menu snapshot; non-blocking, called from button/worker tasks.
void ui_status_set_menu(system_menu_view_t view, uint8_t selected);
// Update the sound-effects setting snapshot and detail notification.
void ui_status_set_sound_effects(bool enabled);
// Wake the display without changing host status or requesting a button hint.
// Returns true when the display was already lit before this wake.
bool ui_status_wake(void);
// Terminal: wait for the status task to finish its last I2C/LVGL operation.
bool ui_status_quiesce(void);
