#ifndef MENU_H
#define MENU_H

#include <stdint.h>
#include <stdbool.h>
#include "switch.h"

typedef enum {
    MENU_KEY_NONE = 0,
    MENU_KEY_UP,
    MENU_KEY_DOWN,
    MENU_KEY_OK
} Menu_Key_t;

void Menu_Init(void);
void Menu_Open(void);
void Menu_Close(void);
bool Menu_IsOpen(void);

void Menu_Update(Menu_Key_t key);
Menu_Key_t ConvertKeyToMenuKey(KeyID_t key);
#endif