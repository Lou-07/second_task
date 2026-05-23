#ifndef RELAY_AC_DC_H
#define RELAY_AC_DC_H
#include <stdint.h>

// 耦合模式枚举
typedef enum {
    COUPLING_DC = 0,
    COUPLING_AC = 1
} Coupling_Mode_t;

void Relay_Init(void);

void Relay_ToggleCoupling(void); // 切换耦合模式
#endif