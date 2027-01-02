#include "system_menu.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    system_menu_t menu;
    system_menu_init(&menu);
    assert(menu.view == SYSTEM_MENU_CLOSED);
    assert(!system_menu_is_open(&menu));
    assert(system_menu_click(&menu) == SYSTEM_MENU_CMD_NONE);
    assert(!system_menu_move(&menu, 1));
    assert(!system_menu_close(&menu));

    assert(system_menu_open(&menu));
    assert(menu.view == SYSTEM_MENU_LIST && menu.selected == SYSTEM_MENU_ITEM_SOUND);
    assert(!system_menu_open(&menu));

    // Navigation wraps in both directions.
    assert(system_menu_move(&menu, 1) && menu.selected == SYSTEM_MENU_ITEM_AUTO_SEND);
    assert(system_menu_move(&menu, 1) && menu.selected == SYSTEM_MENU_ITEM_ABOUT);
    assert(system_menu_move(&menu, 1) && menu.selected == SYSTEM_MENU_ITEM_SOUND);
    assert(system_menu_move(&menu, -1) && menu.selected == SYSTEM_MENU_ITEM_ABOUT);
    assert(!system_menu_move(&menu, 0));

    // Toggle actions do not change the selection or view.
    assert(system_menu_click(&menu) == SYSTEM_MENU_CMD_VIEW_CHANGED);
    assert(menu.view == SYSTEM_MENU_ABOUT && menu.selected == SYSTEM_MENU_ITEM_ABOUT);
    assert(!system_menu_move(&menu, 1));
    assert(system_menu_click(&menu) == SYSTEM_MENU_CMD_VIEW_CHANGED);
    assert(menu.view == SYSTEM_MENU_LIST && menu.selected == SYSTEM_MENU_ITEM_ABOUT);

    assert(system_menu_move(&menu, -1) && menu.selected == SYSTEM_MENU_ITEM_AUTO_SEND);
    assert(system_menu_click(&menu) == SYSTEM_MENU_CMD_TOGGLE_AUTO_SEND);
    assert(system_menu_move(&menu, -1) && menu.selected == SYSTEM_MENU_ITEM_SOUND);
    assert(system_menu_click(&menu) == SYSTEM_MENU_CMD_TOGGLE_SOUND);
    assert(menu.view == SYSTEM_MENU_LIST && menu.selected == SYSTEM_MENU_ITEM_SOUND);

    // About returns to the list; long press closes from either view.
    assert(system_menu_move(&menu, 1) && system_menu_move(&menu, 1));
    assert(system_menu_click(&menu) == SYSTEM_MENU_CMD_VIEW_CHANGED);
    assert(menu.view == SYSTEM_MENU_ABOUT);
    assert(system_menu_close(&menu) && menu.view == SYSTEM_MENU_CLOSED);
    assert(!system_menu_is_open(&menu));

    assert(system_menu_open(&menu) && menu.selected == SYSTEM_MENU_ITEM_SOUND);
    puts("System menu policy tests: PASS");
    return 0;
}
