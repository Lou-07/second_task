#include "tigger.h"
#include "ti_msp_dl_config.h"
#include "adc_wave.h"

static volatile bool g_trigger_flag = false;     // 触发标志
volatile bool g_trigger_enabled = true;   // 触发使能
static volatile bool g_trigger_busy = false;     // 忙标志（正在采集）
static Trigger_Mode_t g_trigger_mode = TRIG_MODE_NORMAL;

#define DAC_STANDARD    3.3f
#define DAC_MAX_CODE 4095 
static float g_trigger_level = 1.65f;
static volatile int32_t sample_count=0;

volatile uint8_t trigger_flag=0;

uint8_t get_trigger_flag(void){
    return trigger_flag;
};
void set_flag(uint8_t num){
    trigger_flag=num;
};
void GROUP1_IRQHandler(void)
{
    uint32_t gpio_flag =
        DL_GPIO_getEnabledInterruptStatus(GPIO_SWITCH_PORT, GPIO_SWITCH_tigger_PIN);

    uint32_t gpio_encoder = DL_GPIO_getEnabledInterruptStatus(GPIO_Encoder_PORT, GPIO_Encoder_PIN_0_PIN);

    if ((gpio_flag & GPIO_SWITCH_tigger_PIN) != 0) {

        DL_GPIO_clearInterruptStatus(GPIO_SWITCH_PORT, GPIO_SWITCH_tigger_PIN);

        if (g_trigger_enabled && !g_trigger_busy) {
            g_trigger_busy = true;
            g_trigger_flag = true;
            trigger_flag = 1;

            if (g_trigger_mode == TRIG_MODE_SINGLE) {
                g_trigger_enabled = false;
            }

            DL_GPIO_disableInterrupt(GPIO_SWITCH_PORT,GPIO_SWITCH_tigger_PIN);
        }
    }

    if ((gpio_encoder & GPIO_Encoder_PIN_0_PIN) != 0) {

        if (DL_GPIO_readPins(GPIO_Encoder_PORT, GPIO_Encoder_PIN_1_PIN)) {
            sample_count++;
        } else {
            sample_count--;
        }

        DL_GPIO_clearInterruptStatus(GPIO_Encoder_PORT, GPIO_Encoder_PIN_0_PIN);
    }
}

void Trigger_Init(void) {
 
    NVIC_EnableIRQ(GPIO_Encoder_INT_IRQN ); //都是a接口
    g_trigger_flag = false;
}


bool Trigger_IsTriggered(void) {
    return g_trigger_flag;
}

void Trigger_Done(void) {
    g_trigger_flag = false;
    g_trigger_busy = false;
}
void Trigger_SetMode(Trigger_Mode_t mode) {
    g_trigger_mode = mode;
    g_trigger_enabled = true;
    g_trigger_busy = false;
    g_trigger_flag = false;
}


void Trigger_Arm(void) {
    g_trigger_enabled = true;
    g_trigger_busy = false;
    g_trigger_flag = false;
}//重新启动

uint32_t get_sample_count(void){

    return sample_count;
}
void Trigger_SetLevel(float voltage)
{
    if (voltage < 0.0f)   voltage = 0.0f;
    if (voltage > DAC_STANDARD) voltage = DAC_STANDARD;

    g_trigger_level = voltage;
    
    uint16_t code = (uint16_t)((voltage / DAC_STANDARD) * DAC_MAX_CODE);

    DL_DAC12_output12(DAC0, code);
    DL_DAC12_enable(DAC0);
}