#ifndef FFT_H
#define FFT_H

#include <stdint.h>
#include <stdbool.h>

#define FFT_SIZE             512
#define FFT_SIZE_HALF        (FFT_SIZE / 2)
#define FFT_MAX_HARMONICS    5

#define FFT_AVG_ALPHA        0.25f//// 频谱平均系数，越小越平滑，越大响应越快

typedef struct
{
    bool valid;

    float fundamental_freq;
    float fundamental_mag;
    uint16_t fundamental_bin;

    uint8_t harmonic_count;
    float harmonic_freq[FFT_MAX_HARMONICS];
    float harmonic_mag[FFT_MAX_HARMONICS];

} FFT_Result_t;

void FFT_Init(void);

const FFT_Result_t *FFT_Analyze(float sample_rate);

const float *FFT_GetMagnitude(void);
const float *FFT_GetNormalizedMag(void);

void FFT_ResetAverage(void);

bool FFT_IsMode(void);
void FFT_ToggleMode(void);
bool FFT_UpdateDisplay(void);
float FFT_MeasurePhaseDiff_Stable(volatile uint16_t *ch1,volatile uint16_t *ch2, uint32_t len,bool *valid);
#endif