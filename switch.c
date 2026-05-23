#include "switch.h"
#include "ti_msp_dl_config.h"
#include <stdbool.h>
#include <stdint.h>

static KeyContext_t key_ctx[KEY_NUM];
static volatile uint32_t g_systick_ms = 0;


void switch_timer_start(void)
{
    NVIC_EnableIRQ(TIMER_2_INST_INT_IRQN);
    DL_TimerA_startCounter(TIMER_2_INST);
}//1ms定时器（消抖）


static uint32_t HAL_GetTick(void)
{
    return g_systick_ms;
}



static bool HAL_ReadButtonPin(KeyID_t id)
{
    switch (id) {
        case KEY_MENU_UP:
            return ((DL_GPIO_readPins(GPIO_MENU_UP_PORT,GPIO_MENU_UP_PIN) & GPIO_MENU_UP_PIN) == 0);

        case KEY_MENU_DOWN:
            return ((DL_GPIO_readPins(GPIO_MENU_DOWN_PORT,GPIO_MENU_DOWN_PIN) & GPIO_MENU_DOWN_PIN) == 0);

        case KEY_MENU_OK:
            return ((DL_GPIO_readPins(GPIO_MENU_OK_PORT, GPIO_MENU_OK_PIN) & GPIO_MENU_OK_PIN) == 0);

        default:
            return false;
    }
}



void TIMER_2_INST_IRQHandler(void)
{
    switch (DL_TimerA_getPendingInterrupt(TIMER_2_INST)) {
        case DL_TIMER_IIDX_ZERO:
            g_systick_ms++;
            break;

        default:
            break;
    }
}


// ======================== 按键状态机 ========================

static bool Key_StateMachine_Run(KeyContext_t *ctx, KeyID_t id)
{
    bool is_valid_press = false;
    bool is_pin_low = HAL_ReadButtonPin(id);

    switch (ctx->state) {
        case KEY_STATE_IDLE:
            if (is_pin_low) {
                ctx->start_time = HAL_GetTick();
                ctx->state = KEY_STATE_DEBOUNCE;
            }
            break;

        case KEY_STATE_DEBOUNCE:
            if ((HAL_GetTick() - ctx->start_time) >= 20) {
                if (is_pin_low) {
                    ctx->state = KEY_STATE_PRESSED;
                } else {
                    ctx->state = KEY_STATE_IDLE;
                }
            }
            break;

        case KEY_STATE_PRESSED:
            is_valid_press = true;
            ctx->state = KEY_STATE_WAIT_RELEASE;
            break;

        case KEY_STATE_WAIT_RELEASE:
            if (!is_pin_low) {
                ctx->state = KEY_STATE_IDLE;
            }
            break;

        default:
            ctx->state = KEY_STATE_IDLE;
            break;
    }

    return is_valid_press;
}


// ======================== 公共接口 ========================

void KEY_Init(void)
{
    for (int i = 0; i < KEY_NUM; i++) {
        key_ctx[i].state = KEY_STATE_IDLE;
        key_ctx[i].start_time = 0;
    }
}


KeyID_t KEY_Scan(void)
{
    for (int i = 0; i < KEY_NUM; i++) {
        if (Key_StateMachine_Run(&key_ctx[i], (KeyID_t)i)) {
            return (KeyID_t)i;
        }
    }

    return KEY_NUM;
}