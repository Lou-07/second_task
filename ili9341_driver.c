#include "ili9341_driver.h"
#include "spi_hw.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>
#include "font.h"

uint16_t BACK_COLOR, POINT_COLOR;


// ======================== 简单延时 ========================

 static void delayms(unsigned int nms)
{
    volatile uint32_t i, j;

    for (i = 0; i < nms; i++) {
        for (j = 0; j < 8000; j++);
    }
}


// ======================== ILI9341 底层写命令/数据 ========================

void ILI9341_wr_data8(char da)
{
    ILI9341_CS_L;
    ILI9341_RS_H;
    SPI_WriteByte(da);
    ILI9341_CS_H;
}

void ILI9341_wr_data(int da)
{
    ILI9341_CS_L;
    ILI9341_RS_H;
    SPI_WriteByte(da >> 8);
    SPI_WriteByte(da & 0xFF);
    ILI9341_CS_H;
}

void ILI9341_wr_reg(char da)
{
    ILI9341_CS_L;
    ILI9341_RS_L;
    SPI_WriteByte(da);
    ILI9341_CS_H;
}

void ILI9341_wr_reg_data(int reg, int da)
{
    ILI9341_wr_reg(reg);
    ILI9341_wr_data(da);
}


// ======================== 设置显示区域 ========================

void ILI9341_address_set(unsigned int x1,
                         unsigned int y1,
                         unsigned int x2,
                         unsigned int y2)
{
    if (x1 >= X_MAX_PIXEL) x1 = X_MAX_PIXEL - 1;
    if (x2 >= X_MAX_PIXEL) x2 = X_MAX_PIXEL - 1;
    if (y1 >= Y_MAX_PIXEL) y1 = Y_MAX_PIXEL - 1;
    if (y2 >= Y_MAX_PIXEL) y2 = Y_MAX_PIXEL - 1;

    ILI9341_wr_reg(0x2A);
    ILI9341_wr_data8(x1 >> 8);
    ILI9341_wr_data8(x1);
    ILI9341_wr_data8(x2 >> 8);
    ILI9341_wr_data8(x2);

    ILI9341_wr_reg(0x2B);
    ILI9341_wr_data8(y1 >> 8);
    ILI9341_wr_data8(y1);
    ILI9341_wr_data8(y2 >> 8);
    ILI9341_wr_data8(y2);

    ILI9341_wr_reg(0x2C);
}


// ======================== 初始化 ========================

void ILI9341_init(uint16_t Color)
{
    ILI9341_RST_L;
    delayms(100);

    ILI9341_RST_H;
    delayms(50);

    ILI9341_LED_H;

    ILI9341_wr_reg(0xCB);
    ILI9341_wr_data8(0x39);
    ILI9341_wr_data8(0x2C);
    ILI9341_wr_data8(0x00);
    ILI9341_wr_data8(0x34);
    ILI9341_wr_data8(0x02);

    ILI9341_wr_reg(0xCF);
    ILI9341_wr_data8(0x00);
    ILI9341_wr_data8(0xC1);
    ILI9341_wr_data8(0x30);

    ILI9341_wr_reg(0xE8);
    ILI9341_wr_data8(0x85);
    ILI9341_wr_data8(0x00);
    ILI9341_wr_data8(0x78);

    ILI9341_wr_reg(0xEA);
    ILI9341_wr_data8(0x00);
    ILI9341_wr_data8(0x00);

    ILI9341_wr_reg(0xED);
    ILI9341_wr_data8(0x64);
    ILI9341_wr_data8(0x03);
    ILI9341_wr_data8(0x12);
    ILI9341_wr_data8(0x81);

    ILI9341_wr_reg(0xF7);
    ILI9341_wr_data8(0x20);

    ILI9341_wr_reg(0xC0);
    ILI9341_wr_data8(0x23);

    ILI9341_wr_reg(0xC1);
    ILI9341_wr_data8(0x10);

    ILI9341_wr_reg(0xC5);
    ILI9341_wr_data8(0x3E);
    ILI9341_wr_data8(0x28);

    ILI9341_wr_reg(0xC7);
    ILI9341_wr_data8(0x86);

    ILI9341_wr_reg(0x36);

#ifdef USE_HORIZONTAL
    /*
     * 你现在竖屏用 0x48。
     * 如果横屏显示不对，再改回 0xE8 或 0x28。
     */
    ILI9341_wr_data8(0x48);
#else
    ILI9341_wr_data8(0xE8);
#endif

    ILI9341_wr_reg(0x3A);
    ILI9341_wr_data8(0x55);

    ILI9341_wr_reg(0xB1);
    ILI9341_wr_data8(0x00);
    ILI9341_wr_data8(0x18);

    ILI9341_wr_reg(0xB6);
    ILI9341_wr_data8(0x08);
    ILI9341_wr_data8(0x82);
    ILI9341_wr_data8(0x27);

    ILI9341_wr_reg(0xF2);
    ILI9341_wr_data8(0x00);

    ILI9341_wr_reg(0x26);
    ILI9341_wr_data8(0x01);

    ILI9341_wr_reg(0xE0);
    ILI9341_wr_data8(0x0F);
    ILI9341_wr_data8(0x31);
    ILI9341_wr_data8(0x2B);
    ILI9341_wr_data8(0x0C);
    ILI9341_wr_data8(0x0E);
    ILI9341_wr_data8(0x08);
    ILI9341_wr_data8(0x4E);
    ILI9341_wr_data8(0xF1);
    ILI9341_wr_data8(0x37);
    ILI9341_wr_data8(0x07);
    ILI9341_wr_data8(0x10);
    ILI9341_wr_data8(0x03);
    ILI9341_wr_data8(0x0E);
    ILI9341_wr_data8(0x09);
    ILI9341_wr_data8(0x00);

    ILI9341_wr_reg(0xE1);
    ILI9341_wr_data8(0x00);
    ILI9341_wr_data8(0x0E);
    ILI9341_wr_data8(0x14);
    ILI9341_wr_data8(0x03);
    ILI9341_wr_data8(0x11);
    ILI9341_wr_data8(0x07);
    ILI9341_wr_data8(0x31);
    ILI9341_wr_data8(0xC1);
    ILI9341_wr_data8(0x48);
    ILI9341_wr_data8(0x08);
    ILI9341_wr_data8(0x0F);
    ILI9341_wr_data8(0x0C);
    ILI9341_wr_data8(0x31);
    ILI9341_wr_data8(0x36);
    ILI9341_wr_data8(0x0F);

    ILI9341_wr_reg(0x11);
    delayms(200);

    ILI9341_wr_reg(0x29);
    ILI9341_wr_reg(0x2C);

    BACK_COLOR = Color;
    ILI9341_clear(Color);
    BACK_COLOR = Color;
}


// ======================== 快速填充 / 清屏 ========================

void ILI9341_fill(uint16_t xsta,
                  uint16_t ysta,
                  uint16_t xend,
                  uint16_t yend,
                  uint16_t color)
{
    if (xsta >= X_MAX_PIXEL) return;
    if (ysta >= Y_MAX_PIXEL) return;

    if (xend >= X_MAX_PIXEL) xend = X_MAX_PIXEL - 1;
    if (yend >= Y_MAX_PIXEL) yend = Y_MAX_PIXEL - 1;

    if (xend < xsta) return;
    if (yend < ysta) return;

    uint32_t pixel_count =
        (uint32_t)(xend - xsta + 1) *
        (uint32_t)(yend - ysta + 1);

    uint8_t high = color >> 8;
    uint8_t low  = color & 0xFF;

    ILI9341_address_set(xsta, ysta, xend, yend);

    ILI9341_CS_L;
    ILI9341_RS_H;

    while (pixel_count--) {
        SPI_WriteByte(high);
        SPI_WriteByte(low);
    }

    ILI9341_CS_H;
}

void ILI9341_clear(uint16_t Color)
{
    BACK_COLOR = Color;

    ILI9341_fill(0,
                 0,
                 X_MAX_PIXEL - 1,
                 Y_MAX_PIXEL - 1,
                 Color);
}


// ======================== 画点 ========================

void ILI9341_draw_point(uint16_t x, uint16_t y, uint16_t COLOR)
{
    if (x >= X_MAX_PIXEL) return;
    if (y >= Y_MAX_PIXEL) return;

    ILI9341_address_set(x, y, x, y);
    ILI9341_wr_data(COLOR);
}

void ILI9341_draw_point_big(uint16_t x, uint16_t y, uint16_t COLOR)
{
    if (x == 0 || y == 0) {
        ILI9341_draw_point(x, y, COLOR);
        return;
    }

    ILI9341_fill(x - 1, y - 1, x + 1, y + 1, COLOR);
}


// ======================== 快速竖线 / 横线 ========================

void ILI9341_draw_fast_vline(uint16_t x,
                             uint16_t y1,
                             uint16_t y2,
                             uint16_t color)
{
    if (x >= X_MAX_PIXEL) return;

    if (y1 > y2) {
        uint16_t t = y1;
        y1 = y2;
        y2 = t;
    }

    if (y1 >= Y_MAX_PIXEL) return;
    if (y2 >= Y_MAX_PIXEL) y2 = Y_MAX_PIXEL - 1;

    ILI9341_fill(x, y1, x, y2, color);
}

void ILI9341_draw_fast_hline(uint16_t x1,
                             uint16_t x2,
                             uint16_t y,
                             uint16_t color)
{
    if (y >= Y_MAX_PIXEL) return;

    if (x1 > x2) {
        uint16_t t = x1;
        x1 = x2;
        x2 = t;
    }

    if (x1 >= X_MAX_PIXEL) return;
    if (x2 >= X_MAX_PIXEL) x2 = X_MAX_PIXEL - 1;

    ILI9341_fill(x1, y, x2, y, color);
}


// ======================== 画线 ========================

void ILI9341_draw_line(uint16_t x1,
                       uint16_t y1,
                       uint16_t x2,
                       uint16_t y2,
                       uint16_t COLOR)
{
    if (x1 == x2) {
        ILI9341_draw_fast_vline(x1, y1, y2, COLOR);
        return;
    }

    if (y1 == y2) {
        ILI9341_draw_fast_hline(x1, x2, y1, COLOR);
        return;
    }

    int dx = (int)x2 - (int)x1;
    int dy = (int)y2 - (int)y1;

    int sx = (dx >= 0) ? 1 : -1;
    int sy = (dy >= 0) ? 1 : -1;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    int err = dx - dy;

    while (1) {
        ILI9341_draw_point(x1, y1, COLOR);

        if (x1 == x2 && y1 == y2) {
            break;
        }

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x1 = (uint16_t)((int)x1 + sx);
        }

        if (e2 < dx) {
            err += dx;
            y1 = (uint16_t)((int)y1 + sy);
        }
    }
}


// ======================== 画矩形 ========================

void ILI9341_draw_rectangle(uint16_t x1,
                            uint16_t y1,
                            uint16_t x2,
                            uint16_t y2,
                            uint16_t COLOR)
{
    ILI9341_draw_fast_hline(x1, x2, y1, COLOR);
    ILI9341_draw_fast_hline(x1, x2, y2, COLOR);
    ILI9341_draw_fast_vline(x1, y1, y2, COLOR);
    ILI9341_draw_fast_vline(x2, y1, y2, COLOR);
}


// ======================== 画圆：如果你没用，也可以删掉 ========================

void ILI9341_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t COLOR)
{
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;

    while (x <= y) {
        ILI9341_draw_point(x0 + x, y0 + y, COLOR);
        ILI9341_draw_point(x0 - x, y0 + y, COLOR);
        ILI9341_draw_point(x0 + x, y0 - y, COLOR);
        ILI9341_draw_point(x0 - x, y0 - y, COLOR);
        ILI9341_draw_point(x0 + y, y0 + x, COLOR);
        ILI9341_draw_point(x0 - y, y0 + x, COLOR);
        ILI9341_draw_point(x0 + y, y0 - x, COLOR);
        ILI9341_draw_point(x0 - y, y0 - x, COLOR);

        if (d < 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }

        x++;
    }
}


// ======================== 显示字符 ========================

void ILI9341_draw_char(uint16_t x,
                       uint16_t y,
                       char num,
                       uint8_t mode,
                       uint16_t COLOR)
{
    uint8_t temp;
    uint8_t pos, t;
    uint16_t x0 = x;
    uint16_t colortemp = COLOR;

    if (x > X_MAX_PIXEL - 8) return;
    if (y > Y_MAX_PIXEL - 16) return;

    if (num < ' ' || num > '~') {
        num = ' ';
    }

    num = num - ' ';

    if (!mode) {
        ILI9341_address_set(x, y, x + 8 - 1, y + 16 - 1);

        for (pos = 0; pos < 16; pos++) {
            temp = asc2_1608[(uint16_t)num * 16 + pos];

            for (t = 0; t < 8; t++) {
                if (temp & 0x01) {
                    POINT_COLOR = colortemp;
                } else {
                    POINT_COLOR = BACK_COLOR;
                }

                ILI9341_wr_data(POINT_COLOR);
                temp >>= 1;
                x++;
            }

            x = x0;
            y++;
        }
    } else {
        for (pos = 0; pos < 16; pos++) {
            temp = asc2_1608[(uint16_t)num * 16 + pos];

            for (t = 0; t < 8; t++) {
                if (temp & 0x01) {
                    ILI9341_draw_point(x + t, y + pos, colortemp);
                }

                temp >>= 1;
            }
        }
    }

    POINT_COLOR = colortemp;
}


// ======================== 显示字符串 ========================

void ILI9341_draw_string(uint16_t x,
                         uint16_t y,
                         const char *p,
                         uint16_t COLOR)
{
    while (*p != '\0') {
        if (x > X_MAX_PIXEL - 8) {
            x = 0;
            y += 16;
        }

        if (y > Y_MAX_PIXEL - 16) {
            return;
        }

        ILI9341_draw_char(x, y, *p, 0, COLOR);

        x += 8;
        p++;
    }
}


