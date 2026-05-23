#include "arm_math.h"
#include "ti_msp_dl_config.h"
#include "ili9341_driver.h"
#include "spi_hw.h"
#include "adc_wave.h"
#include "reveal_wave.h"
#include "switch.h"
#include "tigger.h"
#include "measure.h"
#include "speed_control.h"
#include "auto.h"
#include "calibration.h"
#include "relay_ac_dc.h"
#include "fft.h"
#include "vdiv.h"
#include "menu.h"
uint32_t flag=0;
static Measure_Result_t g_meas1;
static Measure_Result_t g_meas2;
static FFT_Result_t g_fft_show_result;
float g_phase_diff = 0.0f;   // 相位差
int32_t last_sample_count = 0;
int32_t encoder_count=0;
int num2=0;
int main(void)
{   
    SYSCFG_DL_init();
    ILI9341_init(BLACK);        // 屏幕初始化
    FFT_Init();
    KEY_Init();
    Menu_Init();
    VDiv_Init();
    Relay_Init();

    switch_timer_start();

    Waveform_SetVDiv(1.0f); // 设置初始档位 1V/div
    Waveform_Init();        // 画网格
    Waveform_InitBuffers();

    ADC_Sampler_Init();
    // DL_TimerG_startCounter(PWM_0_INST);
    //DL_TimerG_startCounter(PWM_1_INST);
    Trigger_Init();
    Trigger_SetMode(TRIG_MODE_NORMAL);
    
    SpeedControl_Init(32000000);
    SpeedControl_SetStepMultiplier(2);   // 每脉冲改变2个单位，调节更快速

    UI_UpdateTopBar(SpeedControl_GetString(), 1.0f, 0.0f);
    UI_UpdateBottomBar(0.0f, 0.0f, 0.0f, 0.0f);
    Auto_SetSpeed();
while (1)
{
     if (get_trigger_flag()) {
    set_flag(0);

    ADC_StopSampling();

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    ADC_StartSampling();
  }
    KeyID_t raw_key = KEY_Scan();
    Menu_Key_t menu_key=ConvertKeyToMenuKey(raw_key);

    // 菜单已经打开：只处理菜单，不刷新波形，防止波形覆盖菜单
    if (Menu_IsOpen()) {
        Menu_Update(menu_key);
        continue;
    }


    if (menu_key == MENU_KEY_OK) {
        Menu_Open();
        continue;
    }

    encoder_count = get_sample_count();

    int32_t delta = encoder_count - last_sample_count;

    if (delta != 0) {
        last_sample_count = encoder_count;

        SpeedControl_Update(delta);

        // 采样率改变后，FFT 平均数据要清掉
        FFT_ResetAverage();

        if (FFT_IsMode()) {
            UI_UpdateTopBar("FFT", Waveform_GetVDiv(),g_phase_diff);
        } else {
            UI_UpdateTopBar(SpeedControl_GetString(), Waveform_GetVDiv(),g_phase_diff);
        }
    }


    if (FFT_UpdateDisplay()) {
        continue;
    }


    if (Trigger_IsTriggered()) {
    if (adc_data1_ready && adc_data2_ready) {
        adc_data1_ready = 0;
        adc_data2_ready = 0;

        Measure_Channel(ch1_buffer, 512, &g_meas1, 0);
        Measure_Channel(ch2_buffer, 512, &g_meas2, 1);

        Display_Mode_t mode = Get_Display_Mode();

        if (mode == DISP_MODE_CH1_ONLY) {

            Waveform_UpdateCH1(ch1_buffer, 200, YELLOW);
            g_phase_diff = 0.0;
            UI_UpdateBottomBar(g_meas1.freq,g_meas1.vpp, 0.0,0.0);
        } else if (mode == DISP_MODE_CH2_ONLY) {

            Waveform_UpdateCH2(ch2_buffer, 200, CYAN);
            g_phase_diff = 0.0;
            UI_UpdateBottomBar(0.0,0.0, g_meas2.freq,g_meas2.vpp);
        } else {
            Waveform_UpdateDual(ch1_buffer, ch2_buffer, 200);
           bool phase_ok = false;

g_phase_diff = -FFT_MeasurePhaseDiff_Stable(ch1_buffer,ch2_buffer,512,&phase_ok);

if (!phase_ok) {
    g_phase_diff = 0.0f;
}
            UI_UpdateBottomBar(g_meas1.freq,g_meas1.vpp, g_meas2.freq,g_meas2.vpp);
        }

        UI_UpdateTopBar(SpeedControl_GetString(),Waveform_GetVDiv(),g_phase_diff);

        Trigger_Done();
        DL_GPIO_clearInterruptStatus(GPIO_SWITCH_PORT, GPIO_SWITCH_tigger_PIN);
    DL_GPIO_enableInterrupt(GPIO_SWITCH_PORT,GPIO_SWITCH_tigger_PIN);
    }
}
}
}