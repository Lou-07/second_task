#include "reveal_wave.h"
#include "ili9341_driver.h"
#include <string.h>
#include <stdio.h>
#include "fft.h"

static float g_vdiv = 1.0f;
static float g_v_offset = 0.0f;

#define ADC_VREF        3.3f
#define ADC_MAX_VAL     4095.0f
#define ADC_ZERO_CODE        2048.0f
#define ADC_COUNTS_PER_DIV   512.0f // 4096 / 8div = 512 count/div

static Display_Mode_t g_disp_mode = DISP_MODE_CH1_ONLY;

#define STORAGE_SIZE     512

static int last_y1[STORAGE_SIZE] = {0};
static int last_y2[STORAGE_SIZE] = {0};

static bool ch1_first_draw = true;
static bool ch2_first_draw = true;

static void UI_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    ILI9341_fill(x, y, x + w - 1, y + h - 1, color);
}


static int map_adc_to_y(uint16_t adc_val)
{
    if (adc_val > 4095) {
        adc_val = 4095;
    }

    float adc_div = ((float)adc_val - ADC_ZERO_CODE) / ADC_COUNTS_PER_DIV;

    float offset_div = 0.0f;

    if (g_vdiv > 0.0f) {
        offset_div = g_v_offset / g_vdiv;
    }

    float show_div = adc_div - offset_div;

    int center_y = WAVEFORM_Y_START + WAVEFORM_HEIGHT / 2;
    int y = center_y - (int)(show_div * PIXELS_PER_DIV_Y);

    if (y < WAVEFORM_Y_START) y = WAVEFORM_Y_START;
    if (y > WAVEFORM_Y_END)   y = WAVEFORM_Y_END;

    return y;
}
void Waveform_Init(void)
{
    Waveform_InitBuffers();
    Waveform_DrawGrid();
}

void Waveform_InitBuffers(void)
{
    for (int i = 0; i < STORAGE_SIZE; i++) {
        last_y1[i] = -1;
        last_y2[i] = -1;
    }

}

void Waveform_DrawGrid(void)
{
    ILI9341_fill(0, WAVEFORM_Y_START, SCREEN_WIDTH - 1, WAVEFORM_Y_END, BLACK);

    int dx = SCREEN_WIDTH / GRID_DIV_X;
    int dy = WAVEFORM_HEIGHT / GRID_DIV_Y;

    for (int i = 0; i <= GRID_DIV_X; i++) {
        int x = i * dx;
        if (x >= SCREEN_WIDTH) x = SCREEN_WIDTH - 1;

        ILI9341_draw_line(x, WAVEFORM_Y_START, x, WAVEFORM_Y_END, GRAY);
    }

    for (int i = 0; i <= GRID_DIV_Y; i++) {
        int y = WAVEFORM_Y_START + i * dy;
        if (y > WAVEFORM_Y_END) y = WAVEFORM_Y_END;

        ILI9341_draw_line(0, y, SCREEN_WIDTH - 1, y, GRAY);
    }

    int cx = SCREEN_WIDTH / 2;
    int cy = WAVEFORM_Y_START + WAVEFORM_HEIGHT / 2;

    ILI9341_draw_line(cx, WAVEFORM_Y_START, cx, WAVEFORM_Y_END, DARKBLUE);
    ILI9341_draw_line(0, cy, SCREEN_WIDTH - 1, cy, DARKBLUE);
}

void UI_ClearWaveformArea(void)
{
    UI_FillRect(0, WAVEFORM_Y_START, SCREEN_WIDTH, WAVEFORM_HEIGHT, BLACK);
    Waveform_DrawGrid();
}



static int limit_len(int len)
{
    if (len > STORAGE_SIZE) len = STORAGE_SIZE;
    if (len < 2) len = 2;
    return len;
}

static void erase_last_wave(int *last_y, int len)
{
    for (int i = 1; i < len; i++) {
        if (last_y[i - 1] < WAVEFORM_Y_START || last_y[i - 1] > WAVEFORM_Y_END) continue;
        if (last_y[i] < WAVEFORM_Y_START || last_y[i]  > WAVEFORM_Y_END) continue;

        int x1 = (i - 1) * (SCREEN_WIDTH - 1) / (len - 1);
        int x2 = i * (SCREEN_WIDTH - 1) / (len - 1);

        ILI9341_draw_line(x1, last_y[i - 1], x2, last_y[i], BLACK);
    }
}

static void draw_new_wave(volatile uint16_t *buffer, int len, uint16_t color, int *last_y)
{
    int prev_x = 0;
    int prev_y = map_adc_to_y(buffer[0]);
    last_y[0] = prev_y;

    for (int i = 1; i < len; i++) {
        int x = i * (SCREEN_WIDTH - 1) / (len - 1);
        int y = map_adc_to_y(buffer[i]);

        ILI9341_draw_line(prev_x, prev_y, x, y, color);

        last_y[i] = y;
        prev_x = x;
        prev_y = y;
    }
}


void Waveform_UpdateCH1(volatile uint16_t *buffer, int len, uint16_t color)
{
    len = limit_len(len);

    if (!ch1_first_draw) {
        erase_last_wave(last_y1, len);
    }

    draw_new_wave(buffer, len, color, last_y1);
    ch1_first_draw = false;
}

void Waveform_UpdateCH2(volatile uint16_t *buffer, int len, uint16_t color)
{
    len = limit_len(len);

    if (!ch2_first_draw) {
        erase_last_wave(last_y2, len);
    }

    draw_new_wave(buffer, len, color, last_y2);
    ch2_first_draw = false;
}

void Waveform_UpdateDual(volatile uint16_t *ch1, volatile uint16_t *ch2, int len)
{
    if (len < 2) return;

    // 1. 先擦旧的 CH1 和 CH2
        for (int i = 1; i < len; i++) {
            int x1 = (i - 1) * SCREEN_WIDTH / (len - 1);
            int x2 = i * SCREEN_WIDTH / (len - 1);

            if (last_y1[i - 1] >= 0 && last_y1[i] >= 0) {
                ILI9341_draw_line(x1, last_y1[i - 1],
                                  x2, last_y1[i],
                                  BLACK);
            }

            if (last_y2[i - 1] >= 0 && last_y2[i] >= 0) {
                ILI9341_draw_line(x1, last_y2[i - 1],
                                  x2, last_y2[i],
                                  BLACK);
            }
        }

    int prev_x = 0;
    int prev_y1 = map_adc_to_y(ch1[0]);
    int prev_y2 = map_adc_to_y(ch2[0]);

    last_y1[0] = prev_y1;
    last_y2[0] = prev_y2;

    for (int i = 1; i < len; i++) {
        int x = i * SCREEN_WIDTH / (len - 1);

        int y1 = map_adc_to_y(ch1[i]);
        int y2 = map_adc_to_y(ch2[i]);

        ILI9341_draw_line(prev_x, prev_y1,x, y1, YELLOW);

        ILI9341_draw_line(prev_x, prev_y2,x, y2, CYAN);

        last_y1[i] = y1;
        last_y2[i] = y2;

        prev_x = x;
        prev_y1 = y1;
        prev_y2 = y2;
    }

}


void Waveform_SetVDiv(float v_per_div)
{
    if (v_per_div > 0.0f) {
        g_vdiv = v_per_div;
    }
}

void Waveform_SetVerticalOffset(float offset_v)
{
    g_v_offset = offset_v;
}

float Waveform_GetVDiv(void)
{
    return g_vdiv;
}



void UI_UpdateTopBar(const char *speed_str, float vdiv, float phase_diff)
{
    UI_FillRect(0, 0, SCREEN_WIDTH, UI_TOP_BAR_HEIGHT, BLACK);

    char buf[40];
    int y = 2;

    ILI9341_draw_string(2, y, (char*)speed_str, WHITE);

    if (vdiv >= 1.0f) {
        sprintf(buf, "%.1fV/", vdiv);
    } else if (vdiv >= 0.01f) {
        sprintf(buf, "%.0fmV/", vdiv * 1000.0f);
    } else {
        sprintf(buf, "%.2fV/", vdiv);
    }

    ILI9341_draw_string(85, y, buf, WHITE);

    sprintf(buf, "P:%.1f", phase_diff);
    ILI9341_draw_string(160, y, buf, GREEN);
}



void UI_UpdateBottomBar(float freq1, float vpp1, float freq2, float vpp2)
{
    UI_FillRect(0,SCREEN_HEIGHT - UI_BOTTOM_BAR_HEIGHT,SCREEN_WIDTH,UI_BOTTOM_BAR_HEIGHT,BLACK);

    char buf[40];

    int y1 = SCREEN_HEIGHT - UI_BOTTOM_BAR_HEIGHT + 3;
    int y2 = y1 + 18;

    if (freq1 > 0.0f) {
        if (freq1 < 1000.0f) {
            sprintf(buf, "F1:%.1fHz", freq1);
        } else if (freq1 < 1000000.0f) {
            sprintf(buf, "F1:%.2fk", freq1 / 1000.0f);
        } else {
            sprintf(buf, "F1:%.2fM", freq1 / 1000000.0f);
        }
    } else {
        sprintf(buf, "F1:----");
    }
    ILI9341_draw_string(4, y1, buf, WHITE);

    if (vpp1 > 0.0f) {
        sprintf(buf, "V1:%.2fV", vpp1);
    } else {
        sprintf(buf, "V1:--");
    }
    ILI9341_draw_string(125, y1, buf, WHITE);

    // 第二行：CH2
    if (freq2 > 0.0f) {
        if (freq2 < 1000.0f) {
            sprintf(buf, "F2:%.1fHz", freq2);
        } else if (freq2 < 1000000.0f) {
            sprintf(buf, "F2:%.2fk", freq2 / 1000.0f);
        } else {
            sprintf(buf, "F2:%.2fM", freq2 / 1000000.0f);
        }
    } else {
        sprintf(buf, "F2:----");
    }
    ILI9341_draw_string(4, y2, buf, WHITE);

    if (vpp2 > 0.0f) {
        sprintf(buf, "V2:%.2fV", vpp2);
    } else {
        sprintf(buf, "V2:--");
    }
    ILI9341_draw_string(125, y2, buf, WHITE);
}



void Toggle_Channel_Display(void)
{
    g_disp_mode = (g_disp_mode + 1) % 3;
}

Display_Mode_t Get_Display_Mode(void)
{
    return g_disp_mode;
}

// ======================== FFT 频谱显示：竖屏适配 ========================

void Waveform_DrawFFT(const FFT_Result_t *fft_res, float sample_rate)
{
    UI_ClearWaveformArea();

    const float *mag_norm = FFT_GetNormalizedMag();
    int half_size = FFT_SIZE_HALF;


    for (int i = 0; i < half_size; i += 2) {
        int height = (int)(mag_norm[i] * (WAVEFORM_HEIGHT - 10));

        int x = (i * (SCREEN_WIDTH - 1)) / half_size;

        if (height < 0) height = 0;
        if (height > WAVEFORM_HEIGHT - 10) height = WAVEFORM_HEIGHT - 10;

        ILI9341_draw_line(x,WAVEFORM_Y_END,x,WAVEFORM_Y_END - height,GREEN);
    }

    char buf[64];

    if (fft_res->valid) {
        sprintf(buf,"F0:%.1fHz M:%.2f",fft_res->fundamental_freq,fft_res->fundamental_mag);

        ILI9341_draw_string(4, WAVEFORM_Y_START + 4, buf, YELLOW);

        for (int i = 0; i < fft_res->harmonic_count; i++) {
            float rel_mag = 0.0f;

            if (fft_res->fundamental_mag > 0.000001f) {
                rel_mag = fft_res->harmonic_mag[i] / fft_res->fundamental_mag;
            }

            sprintf(buf,"H%d:%.0fHz %.2f", i + 2, fft_res->harmonic_freq[i],rel_mag);

            ILI9341_draw_string(4, WAVEFORM_Y_START + 22 + i * 16, buf, WHITE);
        }

        sprintf(buf, "Fs:%.0f", sample_rate);
        ILI9341_draw_string(145,SCREEN_HEIGHT - UI_BOTTOM_BAR_HEIGHT - 14,buf,WHITE);
    } else {
        ILI9341_draw_string(10, 120, "FFT Invalid", RED);
    }
}


static int g_last_fft_height[FFT_SIZE_HALF] = {0};
static bool g_fft_first_draw = true;

void Waveform_ResetFFTNoClear(void)
{
    for (int i = 0; i < FFT_SIZE_HALF; i++) {
        g_last_fft_height[i] = 0;
    }

    g_fft_first_draw = true;
}
void Waveform_DrawFFT_NoClear(const FFT_Result_t *fft_res, float sample_rate)
{
    const float *mag_norm = FFT_GetNormalizedMag();
    int half_size = FFT_SIZE_HALF;

    if (g_fft_first_draw) {
        UI_FillRect(0, WAVEFORM_Y_START,  SCREEN_WIDTH, WAVEFORM_HEIGHT, BLACK);

        Waveform_DrawGrid();

        for (int i = 0; i < FFT_SIZE_HALF; i++) {
            g_last_fft_height[i] = 0;
        }

        g_fft_first_draw = false;
    }// 第一次进入 FFT 模式时，清一次波形区。后面每帧不再整屏清空，只擦旧柱子。


    for (int i = 0; i < half_size; i += 2) {
        int old_height = g_last_fft_height[i];

        if (old_height > 0) {
            int x = (i * (SCREEN_WIDTH - 1)) / half_size;
            int y_top_old = WAVEFORM_Y_END - old_height;

            if (y_top_old < WAVEFORM_Y_START) {
                y_top_old = WAVEFORM_Y_START;
            }

            ILI9341_draw_line(x, y_top_old,  x,WAVEFORM_Y_END,BLACK);
        }
    }//先擦掉上一帧的频谱柱。

    for (int i = 0; i < half_size; i += 2) {
        int height = (int)(mag_norm[i] * (WAVEFORM_HEIGHT - 10));

        if (height < 0) {
            height = 0;
        }

        if (height > WAVEFORM_HEIGHT - 10) {
            height = WAVEFORM_HEIGHT - 10;
        }

        int x = (i * (SCREEN_WIDTH - 1)) / half_size;
        int y_top = WAVEFORM_Y_END - height;

        if (y_top < WAVEFORM_Y_START) {
            y_top = WAVEFORM_Y_START;
        }

        ILI9341_draw_line(x,  y_top, x,WAVEFORM_Y_END,GREEN);

        g_last_fft_height[i] = height;
    }


    UI_FillRect(0,WAVEFORM_Y_START,SCREEN_WIDTH,90, BLACK);

    char buf[64];

    if (fft_res->valid) {
        sprintf(buf,"F0:%.1fHz M:%.2f",fft_res->fundamental_freq,fft_res->fundamental_mag);

        ILI9341_draw_string(4,  WAVEFORM_Y_START + 4,  buf,YELLOW);

        for (int i = 0; i < fft_res->harmonic_count; i++) {
            float rel_mag = 0.0f;

            if (fft_res->fundamental_mag > 0.000001f) {
                rel_mag = fft_res->harmonic_mag[i] / fft_res->fundamental_mag;
            }

            sprintf(buf,"H%d:%.0fHz %.2f", i + 2, fft_res->harmonic_freq[i], rel_mag);

            ILI9341_draw_string(4, WAVEFORM_Y_START + 22 + i * 16, buf, WHITE);
        }

        sprintf(buf, "Fs:%.0f", sample_rate);

        ILI9341_draw_string(145,SCREEN_HEIGHT - UI_BOTTOM_BAR_HEIGHT - 14,buf, WHITE);
    } else {
        ILI9341_draw_string(10,WAVEFORM_Y_START + 40,"FFT Invalid", RED);
    }
}