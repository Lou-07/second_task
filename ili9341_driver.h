#ifndef __LCD_H
#define __LCD_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ti_msp_dl_config.h"   // MSPM0 SysConfig 生成的头文件

// ======================== 屏幕尺寸定义 ========================
#define LCD_X_SIZE          320
#define LCD_Y_SIZE          240

#define USE_HORIZONTAL      1       // 1 = 横屏, 0 = 竖屏

#ifdef USE_HORIZONTAL
  #define X_MAX_PIXEL       LCD_Y_SIZE
  #define Y_MAX_PIXEL       LCD_X_SIZE
#else
  #define X_MAX_PIXEL       LCD_X_SIZE
  #define Y_MAX_PIXEL       LCD_Y_SIZE
#endif

// ======================== 引脚控制宏 ========================
// 请根据你实际的 GPIO 连接修改以下端口和引脚号

#define ILI9341_CS_L        DL_GPIO_clearPins(ILI9341_PORT, ILI9341_CS_PIN)
#define ILI9341_CS_H        DL_GPIO_setPins(ILI9341_PORT, ILI9341_CS_PIN)
#define ILI9341_RS_L        DL_GPIO_clearPins(ILI9341_PORT, ILI9341_RS_PIN)
#define ILI9341_RS_H        DL_GPIO_setPins(ILI9341_PORT, ILI9341_RS_PIN)
#define ILI9341_RST_L       DL_GPIO_clearPins(ILI9341_PORT, ILI9341_RST_PIN)
#define ILI9341_RST_H       DL_GPIO_setPins(ILI9341_PORT, ILI9341_RST_PIN)
#define ILI9341_LED_H       DL_GPIO_setPins(ILI9341_PORT, ILI9341_LED_PIN)
#define ILI9341_LED_L       DL_GPIO_clearPins(ILI9341_PORT, ILI9341_LED_PIN)

// ======================== 类型定义 ========================
typedef unsigned char   uint_8;
typedef unsigned short  uint_16;
typedef unsigned int    uint_32;
typedef signed char     int_8;
typedef signed short    int_16;
typedef signed int      int_32;

// ======================== 颜色定义 ========================
#define RGB888_To_RGB565(R,G,B)  (uint16_t)(((R) & 0x1F) << 11 | ((G) & 0x3F) << 5 | ((B) & 0x1F))

#define WHITE               0xFFFF
#define BLACK               0x0000
#define BLUE                0x001F
#define BRED                0xF81F
#define GRED                0xFFE0
#define GBLUE               0x07FF
#define RED                 0xF800
#define GREEN               0x07E0
#define CYAN                0x7FFF
#define YELLOW              0xFFE0
#define BROWN               0xBC40
#define BRRED               0xFC07
#define GRAY                0x8430
#define ORANGE              0xFD20
#define PURPLE              0x8010
#define DARKBLUE            0x01CF
#define LIGHTBLUE           0x7D7C
#define GRAYBLUE            0x5458
#define LIGHTGREEN          0x841F
#define LGRAY               0xC618
#define LGRAYBLUE           0xA651
#define LBBLUE              0x2B12

// ======================== 全局画笔/背景色 ========================
extern uint_16 BACK_COLOR, POINT_COLOR;

void ILI9341_wr_data8(char da);
void ILI9341_wr_data(int da);
void ILI9341_wr_reg(char da);
void ILI9341_wr_reg_data(int reg, int da);

void ILI9341_address_set(unsigned int x1,
                         unsigned int y1,
                         unsigned int x2,
                         unsigned int y2);

void ILI9341_init(uint16_t Color);
void ILI9341_clear(uint16_t Color);

void ILI9341_fill(uint16_t xsta,
                  uint16_t ysta,
                  uint16_t xend,
                  uint16_t yend,
                  uint16_t color);

void ILI9341_draw_point(uint16_t x,
                        uint16_t y,
                        uint16_t COLOR);

void ILI9341_draw_point_big(uint16_t x,
                            uint16_t y,
                            uint16_t COLOR);

void ILI9341_draw_fast_vline(uint16_t x,
                             uint16_t y1,
                             uint16_t y2,
                             uint16_t color);

void ILI9341_draw_fast_hline(uint16_t x1,
                             uint16_t x2,
                             uint16_t y,
                             uint16_t color);

void ILI9341_draw_line(uint16_t x1,
                       uint16_t y1,
                       uint16_t x2,
                       uint16_t y2,
                       uint16_t COLOR);

void ILI9341_draw_rectangle(uint16_t x1,
                            uint16_t y1,
                            uint16_t x2,
                            uint16_t y2,
                            uint16_t COLOR);

void ILI9341_draw_circle(uint16_t x0,
                         uint16_t y0,
                         uint8_t r,
                         uint16_t COLOR);

void ILI9341_draw_char(uint16_t x,
                       uint16_t y,
                       char num,
                       uint8_t mode,
                       uint16_t COLOR);

void ILI9341_draw_string(uint16_t x, uint16_t y,const char *p,  uint16_t COLOR);

#endif /* __LCD_H */