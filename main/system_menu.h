// main/system_menu.h
// Pure navigation policy for the local system menu. Kept free of ESP-IDF/LVGL
// so host tests cover opening, selection wrap, About navigation and closing.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define SYSTEM_MENU_ITEM_COUNT 3U

typedef enum {
    SYSTEM_MENU_CLOSED = 0,
    SYSTEM_MENU_LIST,
    SYSTEM_MENU_ABOUT,
} system_menu_view_t;

typedef enum {
    SYSTEM_MENU_ITEM_SOUND = 0,
    SYSTEM_MENU_ITEM_AUTO_SEND,
    SYSTEM_MENU_ITEM_ABOUT,
} system_menu_item_t;

typedef enum {
    SYSTEM_MENU_CMD_NONE = 0,
    SYSTEM_MENU_CMD_TOGGLE_SOUND,
    SYSTEM_MENU_CMD_TOGGLE_AUTO_SEND,
    SYSTEM_MENU_CMD_VIEW_CHANGED,
    SYSTEM_MENU_CMD_CLOSE,
} system_menu_cmd_t;

typedef struct {
    system_menu_view_t view;
    uint8_t selected;
} system_menu_t;

static inline void system_menu_init(system_menu_t *m)
{
    *m = (system_menu_t){0};
}

static inline bool system_menu_is_open(const system_menu_t *m)
{
    return m->view != SYSTEM_MENU_CLOSED;
}

// Long press while closed opens the list at the first item.
static inline bool system_menu_open(system_menu_t *m)
{
    if (m->view != SYSTEM_MENU_CLOSED) return false;
    m->view = SYSTEM_MENU_LIST;
    m->selected = SYSTEM_MENU_ITEM_SOUND;
    return true;
}

// Long press while open closes the whole menu, including from About.
static inline bool system_menu_close(system_menu_t *m)
{
    if (m->view == SYSTEM_MENU_CLOSED) return false;
    m->view = SYSTEM_MENU_CLOSED;
    return true;
}

// UP/DOWN move the list highlight with wrap-around. Returns true if the
// selection changed; About and the closed state ignore navigation.
static inline bool system_menu_move(system_menu_t *m, int delta)
{
    if (m->view != SYSTEM_MENU_LIST) return false;
    const int count = (int)SYSTEM_MENU_ITEM_COUNT;
    int next = ((int)m->selected + delta) % count;
    if (next < 0) next += count;
    if (next == (int)m->selected) return false;
    m->selected = (uint8_t)next;
    return true;
}

// OK click in the list toggles a setting or opens About. OK click in About
// returns to the list with About still highlighted.
static inline system_menu_cmd_t system_menu_click(system_menu_t *m)
{
    if (m->view == SYSTEM_MENU_LIST) {
        switch ((system_menu_item_t)m->selected) {
        case SYSTEM_MENU_ITEM_SOUND:
            return SYSTEM_MENU_CMD_TOGGLE_SOUND;
        case SYSTEM_MENU_ITEM_AUTO_SEND:
            return SYSTEM_MENU_CMD_TOGGLE_AUTO_SEND;
        case SYSTEM_MENU_ITEM_ABOUT:
            m->view = SYSTEM_MENU_ABOUT;
            return SYSTEM_MENU_CMD_VIEW_CHANGED;
        default:
            return SYSTEM_MENU_CMD_NONE;
        }
    }
    if (m->view == SYSTEM_MENU_ABOUT) {
        m->view = SYSTEM_MENU_LIST;
        m->selected = SYSTEM_MENU_ITEM_ABOUT;
        return SYSTEM_MENU_CMD_VIEW_CHANGED;
    }
    return SYSTEM_MENU_CMD_NONE;
}
