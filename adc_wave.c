#include "adc_wave.h"
#include "ti_msp_dl_config.h"

volatile uint16_t ch1_buffer[ADC_BUFFER_SIZE];
volatile uint16_t ch2_buffer[ADC_BUFFER_SIZE];

volatile uint8_t adc_data1_ready = 0;
volatile uint8_t adc_data2_ready = 0;

#define SYS_CLOCK_HZ    32000000UL

void ADC_Sampler_Init(void) {

    DL_DMA_setSrcAddr(DMA, DMA_CH2_CHAN_ID, (uint32_t)0x40556280);
    DL_DMA_setDestAddr(DMA, DMA_CH2_CHAN_ID, (uint32_t)&ch1_buffer[0]);
    DL_DMA_enableChannel(DMA, DMA_CH2_CHAN_ID);
    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0x40558280);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&ch2_buffer[0]);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
    NVIC_EnableIRQ(ADC12_1_INST_INT_IRQN);
}


void ADC_StartSampling(void) {
    DL_TimerA_startCounter(TIMER_0_INST);
    DL_TimerA_startCounter(TIMER_1_INST);
}

void ADC_StopSampling(void) {
    DL_TimerA_stopCounter(TIMER_0_INST);
    DL_TimerA_stopCounter(TIMER_1_INST);
}



void ADC12_0_INST_IRQHandler(void)
{
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
        case DL_ADC12_IIDX_DMA_DONE:
            DL_TimerA_stopCounter(TIMER_0_INST);
            adc_data1_ready = 1;
            break;
        default:
            break;
    }
}
void ADC12_1_INST_IRQHandler(void)
{
    switch (DL_ADC12_getPendingInterrupt(ADC12_1_INST)) {
        case DL_ADC12_IIDX_DMA_DONE:
            DL_TimerA_stopCounter(TIMER_1_INST);
            adc_data2_ready = 1;
            break;
        default:
            break;
    }
}
