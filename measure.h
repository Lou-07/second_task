#ifndef MEASURE_H
#define MEASURE_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float vmin;       
    float vmax;       
    float vpp;         
    float vavg;  //触发点压
    float freq;         
    float period;       
    float phase_diff;   
    bool  valid;       
} Measure_Result_t;


void Measure_Init(float sample_rate_hz);


void Measure_SetSampleRate(float sample_rate_hz);


void Measure_SetVDiv(float v_div);


void Measure_CalibrateZero(volatile uint16_t *buffer, uint32_t len);

void Measure_Channel(volatile uint16_t *buffer, uint32_t len,Measure_Result_t *result, uint8_t channel);

void Measure_DualChannel(volatile uint16_t *ch1, volatile uint16_t *ch2, uint32_t len, Measure_Result_t *result);

float SpeedControl_GetSampleRate(void);

#endif 
