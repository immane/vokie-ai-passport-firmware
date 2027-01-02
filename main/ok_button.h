// main/ok_button.h
// Pure gesture policy for the bottom OK key. Single click only wakes the
// display (handled on press by the caller); double click emits the legacy
// long-press action; a long press opens or closes the system menu. In the
// menu every short release is an immediate click so selection stays responsive.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define OK_BUTTON_DOUBLE_WINDOW_MS 350U

typedef enum {
    OK_BUTTON_EVENT_PRESS = 0,
    OK_BUTTON_EVENT_RELEASE,
    OK_BUTTON_EVENT_TIMER,
} ok_button_event_t;

typedef enum {
    OK_BUTTON_CMD_NONE = 0,
    OK_BUTTON_CMD_CLICK,
    OK_BUTTON_CMD_DOUBLE,
    OK_BUTTON_CMD_LONG,
} ok_button_cmd_t;

typedef struct {
    bool pressed;
    bool long_fired;
    bool second_press;
    bool awaiting_second;
    uint32_t press_ms;
    uint32_t release_ms;
} ok_button_t;

static inline ok_button_cmd_t ok_button_update(ok_button_t *s, ok_button_event_t event,
                                                uint32_t now_ms, uint32_t long_ms,
                                                uint32_t double_ms, bool menu_open)
{
    if (event == OK_BUTTON_EVENT_PRESS) {
        if (s->pressed) return OK_BUTTON_CMD_NONE;
        s->pressed = true;
        s->long_fired = false;
        s->press_ms = now_ms;
        if (menu_open) {
            s->awaiting_second = false;
            s->second_press = false;
        } else {
            s->second_press = s->awaiting_second &&
                (uint32_t)(now_ms - s->release_ms) <= double_ms;
            s->awaiting_second = false;
        }
        return OK_BUTTON_CMD_NONE;
    }

    if (event == OK_BUTTON_EVENT_TIMER) {
        if (!s->pressed || s->long_fired) return OK_BUTTON_CMD_NONE;
        if ((uint32_t)(now_ms - s->press_ms) < long_ms) return OK_BUTTON_CMD_NONE;
        s->long_fired = true;
        s->awaiting_second = false;
        s->second_press = false;
        return OK_BUTTON_CMD_LONG;
    }

    if (!s->pressed) return OK_BUTTON_CMD_NONE;
    s->pressed = false;
    const bool held = (uint32_t)(now_ms - s->press_ms) >= long_ms;
    const bool had_long = s->long_fired;
    const bool was_second = s->second_press;
    s->second_press = false;
    if (had_long) return OK_BUTTON_CMD_NONE;
    if (held) {
        s->long_fired = true;
        s->awaiting_second = false;
        return OK_BUTTON_CMD_LONG;
    }
    if (menu_open) {
        s->awaiting_second = false;
        return OK_BUTTON_CMD_CLICK;
    }
    if (was_second) {
        s->awaiting_second = false;
        return OK_BUTTON_CMD_DOUBLE;
    }
    s->awaiting_second = true;
    s->release_ms = now_ms;
    return OK_BUTTON_CMD_NONE;
}
