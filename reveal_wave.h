#ifndef REVEAL_WAVE_H
#define REVEAL_WAVE_H

#include <stdint.h>
#include <stdbool.h>
#include "fft.h"

// ILI9341 竖屏：240 x 320
#define SCREEN_WIDTH        240
#define SCREEN_HEIGHT       320

// 网格划分
#define GRID_DIV_X          10      // 水平 10 格
#define GRID_DIV_Y          8       // 垂直 8 格

// UI 布局
#define UI_TOP_BAR_HEIGHT       20
#define UI_BOTTOM_BAR_HEIGHT    40   

// 波形区域边界
#define WAVEFORM_Y_START        UI_TOP_BAR_HEIGHT
#define WAVEFORM_Y_END          (SCREEN_HEIGHT - UI_BOTTOM_BAR_HEIGHT - 1)
#define WAVEFORM_HEIGHT         (WAVEFORM_Y_END - WAVEFORM_Y_START + 1)

// 每格像素数
#define PIXELS_PER_DIV_X        (SCREEN_WIDTH / GRID_DIV_X)
#define PIXELS_PER_DIV_Y        (WAVEFORM_HEIGHT / GRID_DIV_Y)

typedef enum { 
    DISP_MODE_CH1_ONLY = 0,
    DISP_MODE_CH2_ONLY,
    DISP_MODE_DUAL
} Display_Mode_t;

void Waveform_Init(void);
void Waveform_InitBuffers(void);
void Waveform_DrawGrid(void);
void UI_ClearWaveformArea(void);

void Waveform_UpdateCH1(volatile uint16_t *buffer, int len, uint16_t color);
void Waveform_UpdateCH2(volatile uint16_t *buffer, int len, uint16_t color);
void Waveform_UpdateDual(volatile uint16_t *ch1, volatile uint16_t *ch2, int len);

void Waveform_SetVDiv(float v_per_div);
void Waveform_SetVerticalOffset(float offset_v);
float Waveform_GetVDiv(void);

void UI_UpdateTopBar(const char *speed_str, float vdiv, float phase_diff);
void UI_UpdateBottomBar(float freq1, float vpp1, float freq2, float vpp2);

void Toggle_Channel_Display(void);
Display_Mode_t Get_Display_Mode(void);

void Waveform_DrawFFT(const FFT_Result_t *fft_res, float sample_rate);

void Waveform_ResetFFTNoClear(void);
void Waveform_DrawFFT_NoClear(const FFT_Result_t *fft_res, float sample_rate);
#endif