#ifndef AUTO_H
#define AUTO_H

#include <stdint.h>

// 自动设置触发电压（设为信号平均值）
void Auto_SetTrig(void);

// 自动设置垂直灵敏度（使信号幅度占满屏幕）
void Auto_SetVDiv(void);

// 自动设置扫描速度（使屏幕上稳定显示 1～5 个波形）
void Auto_SetSpeed(void);

// 一键 AUTO：自动调整触发电压、垂直灵敏度、扫描速度，并更新 UI
void Auto_SetAll(void);

#endif