#ifndef SPEED_CONTROL_H
#define SPEED_CONTROL_H

#include <stdint.h>
#include <stdbool.h>


void SpeedControl_Init(uint32_t timer_clock_hz);

void SpeedControl_Update(int32_t delta);

const char* SpeedControl_GetString(void);

void SpeedControl_SetStepMultiplier(int32_t multiplier);// 设置每脉冲的步进倍数（加速调节）

void SpeedControl_SetTimeDiv(float time_per_div);//auto_setspeed

#endif