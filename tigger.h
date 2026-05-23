#ifndef TRIGGER_H
#define TRIGGER_H

#include <stdint.h>
#include <stdbool.h>
#include "ti_msp_dl_config.h"

extern volatile bool g_trigger_enabled;

#define GPIO_SWITCH_PORT                                                 (GPIOA)
#define GPIO_SWITCH_tigger_PIN                                   (DL_GPIO_PIN_18) 


typedef enum {
    TRIG_MODE_NORMAL,       // 正常触发：每次触发后自动重新武装
    TRIG_MODE_SINGLE        // 单次触发：触发一次后自动禁用，需手动重新武装
} Trigger_Mode_t;

// 初始化触发电路（使能外部中断
void Trigger_Init(void);

// 检查是否已触发（用于主循环查询）
bool Trigger_IsTriggered(void);

// 清除触发标志
uint8_t get_trigger_flag(void);
void set_flag(uint8_t num);
void Trigger_Done(void);
void Trigger_SetMode(Trigger_Mode_t mode);
void Trigger_Arm(void);

uint32_t get_sample_count(void);

void Trigger_SetLevel(float volatage);
#endif