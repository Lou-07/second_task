#ifndef ADC_WAVE_H
#define ADC_WAVE_H

#include <stdint.h>

#define ADC_BUFFER_SIZE     512        // 每通道采样点数


extern volatile uint16_t ch1_buffer[ADC_BUFFER_SIZE];
extern volatile uint16_t ch2_buffer[ADC_BUFFER_SIZE];

extern volatile uint8_t adc_data1_ready;
extern volatile uint8_t adc_data2_ready;

void ADC_Sampler_Init(void);
void ADC_StartSampling(void);
void ADC_StopSampling(void);

#endif