/* Menu bar and pull-down menus. */
#ifndef MENU_H
#define MENU_H

#include <stdint.h>

#define NMENUS 5u
enum { M_SYSTEM, M_FILE, M_EDIT, M_VIEW, M_SPECIAL };

/* Provided by the desktop: per-item state and the action to run */
uint8_t menu_enabled(uint8_t m, uint8_t i);
uint8_t menu_checked(uint8_t m, uint8_t i);
void menu_action(uint8_t m, uint8_t i);

void menu_init(void);
void menubar_render(int8_t open_menu);
int8_t menu_at_px(uint8_t px);
uint8_t menu_count(uint8_t m);

void dropdown_open(uint8_t m, uint8_t sel);
void dropdown_draw(void);

#endif
