#include "calibration.h"
#include "ti_msp_dl_config.h"
#include "adc_wave.h"
#include "measure.h"
#include "reveal_wave.h"
#include "tigger.h"
#include "vdiv.h"
#include "speed_control.h"

#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#define CALIB_THEORY_VPP        3.3f
#define CALIB_THEORY_FREQ       1000.0f

#define CALIB_SAMPLE_LEN        512
#define CALIB_REPEAT_COUNT      6

#define CALIB_TIME_DIV          0.0002f     // 0.2ms/div

#define CALIB_VDIV_INDEX        VDIV_1V


#define CALIB_VOLT_GAIN_MIN     0.5f
#define CALIB_VOLT_GAIN_MAX     1.5f
#define CALIB_FREQ_GAIN_MIN     0.8f
#define CALIB_FREQ_GAIN_MAX     1.2f



// ======================== Flash 存储地址 ========================
#define FLASH_CALIB_ADDR        0x0001FC00

// ======================== 全局校正数据 ========================
static Calib_Data_t g_calib;

// ======================== 外部变量 ========================
extern volatile uint8_t adc_data1_ready;
extern volatile uint8_t adc_data2_ready;

extern volatile bool g_trigger_enabled;

extern volatile uint16_t ch1_buffer[];
extern volatile uint16_t ch2_buffer[];

// ======================== 简单延时 ========================
static void calib_delay(volatile uint32_t n)
{
    while (n--) {
    }
}

// ======================== 模拟开关控制 ========================

void Mux_Init(void)
{
    Mux_SetMode(MUX_MODE_EXT);
}

void Mux_SetMode(Mux_Mode_t mode)
{
    if (mode == MUX_MODE_CALIB) {
        // 内部校准信号输入
        DL_GPIO_setPins(Output_CH_A0_PORT, Output_CH_A0_PIN);
        DL_GPIO_setPins(Output_CH_A1_PORT, Output_CH_A1_PIN);
        DL_GPIO_setPins(Output_CH2_A0_PORT, Output_CH2_A0_PIN);
        DL_GPIO_setPins(Output_CH2_A1_PORT, Output_CH2_A1_PIN);
    } else {
        // 外部信号输入
        DL_GPIO_clearPins(Output_CH_A0_PORT, Output_CH_A0_PIN);
        DL_GPIO_clearPins(Output_CH_A1_PORT, Output_CH_A1_PIN);
        DL_GPIO_clearPins(Output_CH2_A0_PORT, Output_CH2_A0_PIN);
        DL_GPIO_clearPins(Output_CH2_A1_PORT, Output_CH2_A1_PIN);
    }

    calib_delay(10000);
}

// ======================== Flash 操作 ========================

static void flash_save(const Calib_Data_t *data)
{
    uint32_t len = (sizeof(Calib_Data_t) + 3) & ~0x03;
    uint32_t *src = (uint32_t *)data;

    // 防重复写
    if (memcmp((void *)FLASH_CALIB_ADDR, data, sizeof(Calib_Data_t)) == 0) {
        return;
    }

    __disable_irq();

    DL_FlashCTL_unprotectSector(FLASHCTL,
                                FLASH_CALIB_ADDR,
                                DL_FLASHCTL_REGION_SELECT_MAIN);
    while (FLASHCTL->GEN.STATCMD & 1);

    DL_FlashCTL_eraseMemory(FLASHCTL,
                             FLASH_CALIB_ADDR,
                             DL_FLASHCTL_COMMAND_SIZE_SECTOR);
    while (FLASHCTL->GEN.STATCMD & 1);

    DL_FlashCTL_programMemoryFromRAM(
        FLASHCTL,
        FLASH_CALIB_ADDR,
        src,
        len,
        DL_FLASHCTL_PROGRAM_32_WITHOUT_ECC
    );
    while (FLASHCTL->GEN.STATCMD & 1);

    DL_FlashCTL_protectSector(FLASHCTL,
                              FLASH_CALIB_ADDR,
                              DL_FLASHCTL_REGION_SELECT_MAIN);
    while (FLASHCTL->GEN.STATCMD & 1);

    __enable_irq();
}

static bool flash_load(Calib_Data_t *data)
{
    Calib_Data_t *pflash = (Calib_Data_t *)FLASH_CALIB_ADDR;

    if (pflash->magic != CALIB_MAGIC_NUMBER) {
        return false;
    }

    memcpy(data, pflash, sizeof(Calib_Data_t));
    data->overall_valid = true;

    return true;
}

// ======================== 校准结果检查 ========================

static bool voltage_gain_is_reasonable(float gain)
{
    return (gain > CALIB_VOLT_GAIN_MIN && gain < CALIB_VOLT_GAIN_MAX);
}

static bool freq_gain_is_reasonable(float gain)
{
    return (gain > CALIB_FREQ_GAIN_MIN && gain < CALIB_FREQ_GAIN_MAX);
}

// ======================== 采集一帧数据 ========================

static bool acquire_frame(uint8_t channel, uint16_t *buffer)
{
    bool old_trigger = g_trigger_enabled;

    g_trigger_enabled = false;

    ADC_StopSampling();

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    ADC_StartSampling();

    while (!adc_data1_ready || !adc_data2_ready) {
    }

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    ADC_StopSampling();

    volatile uint16_t *src = (channel == 0) ? ch1_buffer : ch2_buffer;

    for (uint32_t i = 0; i < CALIB_SAMPLE_LEN; i++) {
        buffer[i] = src[i];
    }

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    g_trigger_enabled = old_trigger;
    ADC_StartSampling();

    return true;
}

static float calibrate_voltage(uint8_t channel, bool *ok)
{
    float vpp_sum = 0.0f;
    int valid_cnt = 0;

    *ok = false;

    for (int i = 0; i < CALIB_REPEAT_COUNT; i++) {
        uint16_t buf[CALIB_SAMPLE_LEN];


        Measure_Result_t meas;
        Measure_Channel(buf, CALIB_SAMPLE_LEN, &meas, channel);

        if (meas.valid && meas.vpp > 0.05f) {
            vpp_sum += meas.vpp;
            valid_cnt++;
        }
    }

    if (valid_cnt == 0) {
        return 1.0f;
    }

    float measured_vpp = vpp_sum / (float)valid_cnt;

    if (measured_vpp <= 0.0001f) {
        return 1.0f;
    }

    float gain = CALIB_THEORY_VPP / measured_vpp;

    if (!voltage_gain_is_reasonable(gain)) {
        return gain;
    }

    *ok = true;
    return gain;
}

// ======================== 校准频率增益 ========================

static float calibrate_freq(uint8_t channel, bool *ok)
{
    float freq_sum = 0.0f;
    int valid_cnt = 0;

    *ok = false;

    for (int i = 0; i < CALIB_REPEAT_COUNT; i++) {
        uint16_t buf[CALIB_SAMPLE_LEN];


        Measure_Result_t meas;
        Measure_Channel(buf, CALIB_SAMPLE_LEN, &meas, channel);

        if (meas.valid && meas.freq > 100.0f) {
            freq_sum += meas.freq;
            valid_cnt++;
        }
    }

    if (valid_cnt == 0) {
        return 1.0f;
    }

    float measured_freq = freq_sum / (float)valid_cnt;

    if (measured_freq <= 0.0001f) {
        return 1.0f;
    }

    float gain = CALIB_THEORY_FREQ / measured_freq;

    if (!freq_gain_is_reasonable(gain)) {
        return gain;
    }

    *ok = true;
    return gain;
}

// ======================== 初始化 ========================

void Calib_Init(void)
{
    if (!flash_load(&g_calib)) {
        g_calib.ch1.adc_zero_offset = 0;
        g_calib.ch1.voltage_gain    = 1.0f;
        g_calib.ch1.freq_gain       = 1.0f;
        g_calib.ch1.valid           = false;

        g_calib.ch2.adc_zero_offset = 0;
        g_calib.ch2.voltage_gain    = 1.0f;
        g_calib.ch2.freq_gain       = 1.0f;
        g_calib.ch2.valid           = false;

        g_calib.magic = 0;
        g_calib.overall_valid = false;
    }
}

// ======================== 执行校准 ========================

bool Calib_Perform(void)
{
    UI_UpdateTopBar("Calib...", Waveform_GetVDiv(), 0.0f);

    // 保存旧状态
    bool old_ch1_valid = g_calib.ch1.valid;
    bool old_ch2_valid = g_calib.ch2.valid;

    float old_ch1_voltage_gain = g_calib.ch1.voltage_gain;
    float old_ch1_freq_gain    = g_calib.ch1.freq_gain;

    float old_ch2_voltage_gain = g_calib.ch2.voltage_gain;
    float old_ch2_freq_gain    = g_calib.ch2.freq_gain;

    // 1. 校准时固定档位和时基
    VDiv_Set(CALIB_VDIV_INDEX);
    SpeedControl_SetTimeDiv(CALIB_TIME_DIV);

    // 2. 关闭旧校准，防止旧系数参与新校准
    g_calib.ch1.valid = false;
    g_calib.ch2.valid = false;

    // 3. 切换到内部校准信号
    Mux_SetMode(MUX_MODE_CALIB);
    calib_delay(100000);

    // ======================== 校准 CH1 ========================
    bool ch1_v_ok = false;
    bool ch1_f_ok = false;

    float ch1_v_gain = calibrate_voltage(0, &ch1_v_ok);
    float ch1_f_gain = calibrate_freq(0, &ch1_f_ok);

    if (ch1_v_ok && ch1_f_ok) {
        g_calib.ch1.adc_zero_offset = 0;
        g_calib.ch1.voltage_gain    = ch1_v_gain;
        g_calib.ch1.freq_gain       = ch1_f_gain;
        g_calib.ch1.valid           = true;
    } else {
        // CH1 校准失败，恢复旧值
        g_calib.ch1.voltage_gain = old_ch1_voltage_gain;
        g_calib.ch1.freq_gain    = old_ch1_freq_gain;
        g_calib.ch1.valid        = old_ch1_valid;
    }

    // ======================== 校准 CH2 ========================
    bool ch2_v_ok = false;
    bool ch2_f_ok = false;

    float ch2_v_gain = calibrate_voltage(1, &ch2_v_ok);
    float ch2_f_gain = calibrate_freq(1, &ch2_f_ok);

    if (ch2_v_ok && ch2_f_ok) {
        g_calib.ch2.adc_zero_offset = 0;
        g_calib.ch2.voltage_gain    = ch2_v_gain;
        g_calib.ch2.freq_gain       = ch2_f_gain;
        g_calib.ch2.valid           = true;
    } else {
        // 如果 CH2 没有接内部校准信号，就不要强行标记有效
        g_calib.ch2.voltage_gain = old_ch2_voltage_gain;
        g_calib.ch2.freq_gain    = old_ch2_freq_gain;
        g_calib.ch2.valid        = old_ch2_valid;
    }



    // 5. 判断整体校准是否成功
    g_calib.overall_valid = g_calib.ch1.valid || g_calib.ch2.valid;

    if (!g_calib.overall_valid) {
        UI_UpdateTopBar("Calib ERR", Waveform_GetVDiv(), 0.0f);
        return false;
    }

    // 6. 保存到 Flash
    g_calib.magic = CALIB_MAGIC_NUMBER;
    flash_save(&g_calib);

    UI_UpdateTopBar("Calib OK", Waveform_GetVDiv(), 0.0f);
    return true;
}

// ======================== 获取校准数据 ========================

const Channel_Calib_t *Calib_GetChannel(uint8_t ch)
{
    return (ch == 0) ? &g_calib.ch1 : &g_calib.ch2;
}

// ======================== 应用电压校准 ========================

float Calib_ApplyVoltage(uint8_t ch, float raw_voltage)
{
    const Channel_Calib_t *c = Calib_GetChannel(ch);

    if (c->valid) {
        return raw_voltage * c->voltage_gain;
    }

    return raw_voltage;
}

// ======================== 应用频率校准 ========================

float Calib_ApplyFreq(uint8_t ch, float raw_freq)
{
    const Channel_Calib_t *c = Calib_GetChannel(ch);

    if (c->valid && raw_freq > 0.0f) {
        return raw_freq * c->freq_gain;
    }

    return raw_freq;
}

// ======================== 校准是否有效 ========================

bool Calib_IsValid(void)
{
    return g_calib.overall_valid;
}