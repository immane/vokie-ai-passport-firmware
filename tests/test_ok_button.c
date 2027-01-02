#include "ok_button.h"
#include <assert.h>
#include <stdio.h>

static ok_button_cmd_t event(ok_button_t *s, ok_button_event_t kind, uint32_t now,
                             bool menu_open)
{
    return ok_button_update(s, kind, now, 650, OK_BUTTON_DOUBLE_WINDOW_MS, menu_open);
}

int main(void)
{
    ok_button_t s = {0};

    // Closed menu: the first short release only wakes on press; the second
    // release inside the double window produces the legacy long action once.
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 10, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 100, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 120, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 180, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 300, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 380, false) == OK_BUTTON_CMD_DOUBLE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 390, false) == OK_BUTTON_CMD_NONE);

    // A second press outside the double window starts a new first click.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 800, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 880, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 1231, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 1300, false) == OK_BUTTON_CMD_NONE);
    // Boundary: exactly at the window end still counts as a double click.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 1650, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 1720, false) == OK_BUTTON_CMD_DOUBLE);

    // Long press fires at the exact threshold, deduplicates the timer/driver
    // callbacks, and suppresses the later release.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 2000, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_TIMER, 2649, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_TIMER, 2650, false) == OK_BUTTON_CMD_LONG);
    assert(event(&s, OK_BUTTON_EVENT_TIMER, 2660, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 2700, false) == OK_BUTTON_CMD_NONE);

    // Release itself classifies a long hold if the timer never ran.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 3000, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 3649, false) == OK_BUTTON_CMD_NONE);
    // 3649 was a short release; the next press after the window is fresh.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 4100, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 4750, false) == OK_BUTTON_CMD_LONG);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 4800, false) == OK_BUTTON_CMD_NONE);

    // Inside the menu every short release is an immediate click, never a double.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 5000, true) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 5080, true) == OK_BUTTON_CMD_CLICK);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 5150, true) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 5220, true) == OK_BUTTON_CMD_CLICK);
    // Long press still opens/closes from either view.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 5300, true) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_TIMER, 5950, true) == OK_BUTTON_CMD_LONG);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 6000, true) == OK_BUTTON_CMD_NONE);

    // Awaiting a second press must not survive a transition into the menu.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 7000, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 7080, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 7200, true) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 7280, true) == OK_BUTTON_CMD_CLICK);

    // 32-bit wrap-around preserves both hold and double-click windows.
    assert(event(&s, OK_BUTTON_EVENT_PRESS, UINT32_MAX - 100, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_TIMER, 549, false) == OK_BUTTON_CMD_LONG);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 600, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 1000, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 1050, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_PRESS, 1300, false) == OK_BUTTON_CMD_NONE);
    assert(event(&s, OK_BUTTON_EVENT_RELEASE, 1350, false) == OK_BUTTON_CMD_DOUBLE);
    puts("OK button gesture tests: PASS");
    return 0;
}
