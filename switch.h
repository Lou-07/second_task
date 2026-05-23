#ifndef SWITCH_H
#define SWITCH_H


#include <stdint.h>
#include <stdbool.h>


typedef enum {
    KEY_MENU_UP=0,
    KEY_MENU_DOWN,
    KEY_MENU_OK,
    KEY_NUM
} KeyID_t;


typedef enum {
    KEY_STATE_IDLE,         // 空闲状态
    KEY_STATE_DEBOUNCE,     // 消抖状态
    KEY_STATE_PRESSED,      // 按下状态
    KEY_STATE_WAIT_RELEASE  // 等待释放状态
} KeyState_t;


typedef struct {
    KeyState_t state;
    uint32_t start_time;
} KeyContext_t;


void KEY_Init(void);
void switch_timer_start(void);

KeyID_t KEY_Scan(void);

#endif