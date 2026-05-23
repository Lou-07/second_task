 #include "auto.h"
#include "adc_wave.h"
#include "measure.h"
#include "reveal_wave.h"
#include "speed_control.h"
#include "tigger.h"
#include "vdiv.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>


extern volatile uint8_t adc_data1_ready;
extern volatile uint8_t adc_data2_ready;

extern volatile bool g_trigger_enabled;

extern volatile uint16_t ch1_buffer[];
extern volatile uint16_t ch2_buffer[];

extern float g_phase_diff;


#define AUTO_MEASURE_LEN        512


#define AUTO_MIN_TIME_DIV       0.00001f    // 10us/div
#define AUTO_MAX_TIME_DIV       0.2f    
#define AUTO_TARGET_CYCLES      3.0f        // 希望一屏显示约 3 个周期


#define AUTO_TO_0_01V_MAX_VPP   0.10f
#define AUTO_TO_0_1V_MAX_VPP    1.00f


static uint16_t s_auto_sort_buf[AUTO_MEASURE_LEN];


static uint8_t get_current_channel(void)
{
    Display_Mode_t mode = Get_Display_Mode();

    if (mode == DISP_MODE_CH2_ONLY) {
        return 1;
    }

    return 0;
}

static volatile uint16_t *get_channel_buffer(uint8_t channel)
{
    if (channel == 0) {
        return ch1_buffer;
    } else {
        return ch2_buffer;
    }
}

static void update_bottom_bar_for_channel(uint8_t ch, const Measure_Result_t *meas)
{
    if (meas == NULL) {
        return;
    }

    if (ch == 0) {
        UI_UpdateBottomBar(meas->freq, meas->vpp, 0.0f, 0.0f);
    } else {
        UI_UpdateBottomBar(0.0f, 0.0f, meas->freq, meas->vpp);
    }
}

static void sort_u16(uint16_t *buf, uint32_t len)
{
    for (uint32_t i = 1; i < len; i++) {
        uint16_t key = buf[i];
        int32_t j = (int32_t)i - 1;

        while (j >= 0 && buf[j] > key) {
            buf[j + 1] = buf[j];
            j--;
        }

        buf[j + 1] = key;
    }
}



static bool acquire_and_measure(Measure_Result_t *meas, uint8_t channel)
{
    bool old_trigger = g_trigger_enabled;

    if (meas == NULL) {
        return false;
    }

    memset(meas, 0, sizeof(Measure_Result_t));


    g_trigger_enabled = false;

    ADC_StopSampling();

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    ADC_StartSampling();

    while ((!adc_data1_ready || !adc_data2_ready) ) {
    }

    ADC_StopSampling();

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    volatile uint16_t *buffer = get_channel_buffer(channel);

    Measure_Channel(buffer, AUTO_MEASURE_LEN, meas, channel);

    g_trigger_enabled = old_trigger;

    ADC_StartSampling();

    return true;
}


static void apply_speed_auto(const Measure_Result_t *meas)
{
    if (meas == NULL) {
        return;
    }

    if (!meas->valid || meas->freq <= 0.0f) {
        return;
    }

    float signal_period = 1.0f / meas->freq;

    float target_time_div =
        signal_period * AUTO_TARGET_CYCLES / 10.0f;

    if (target_time_div < AUTO_MIN_TIME_DIV) {
        target_time_div = AUTO_MIN_TIME_DIV;
    }

    if (target_time_div > AUTO_MAX_TIME_DIV) {
        target_time_div = AUTO_MAX_TIME_DIV;
    }

    SpeedControl_SetTimeDiv(target_time_div);
}

/*
 * 从快到慢扫描，避免高频信号在慢速档下混叠。
 */
static bool auto_find_frequency(uint8_t channel, Measure_Result_t *meas)
{
    static const float scan_tdiv[] = {
        0.00001f,    
        0.00002f,    
        0.0002f,    
        0.002f,    
        0.02f,     
        0.2f      
    };

    uint32_t count = sizeof(scan_tdiv) / sizeof(scan_tdiv[0]);

    for (uint32_t i = 0; i < count; i++) {
        SpeedControl_SetTimeDiv(scan_tdiv[i]);

        /*
         * 切换 time/div 后先丢一帧，
         * 防止旧采样率数据影响测量。
         */
        acquire_and_measure(meas, channel);

        /*
         * 正式测量。
         */
        if (!acquire_and_measure(meas, channel)) {
            continue;
        }

        if (meas->valid && meas->freq > 0.0f) {
            return true;
        }
    }

    return false;
}

static bool auto_speed_once(uint8_t ch, Measure_Result_t *meas)
{
    bool ok = auto_find_frequency(ch, meas);

    if (!ok) {
        return false;
    }

    apply_speed_auto(meas);

    /*
     * 切到目标 time/div 后丢一帧，再正式测一帧。
     */
    acquire_and_measure(meas, ch);

    if (!acquire_and_measure(meas, ch)) {
        return false;
    }

    return true;
}


/*
 * 用于 Auto V/div 的抗毛刺 Vpp。
 *
 * 思路：
 * 1. 先得到原始 ADC max-min
 * 2. 再用排序后的 2% 和 98% 点得到 robust_adc_pp
 * 3. 用 meas->vpp 按比例换算成外部 Vpp
 */
static float get_auto_vpp_robust(volatile uint16_t *buf,
                                 uint32_t len,
                                 const Measure_Result_t *meas)
{
    if (buf == NULL || meas == NULL || len < 20) {
        return 0.0f;
    }

    uint16_t adc_max = buf[0];
    uint16_t adc_min = buf[0];

    for (uint32_t i = 0; i < len; i++) {
        uint16_t v = buf[i];

        s_auto_sort_buf[i] = v;

        if (v > adc_max) {
            adc_max = v;
        }

        if (v < adc_min) {
            adc_min = v;
        }
    }

    uint16_t raw_adc_pp = adc_max - adc_min;

    if (raw_adc_pp == 0) {
        return 0.0f;
    }

    sort_u16(s_auto_sort_buf, len);

    /*
     * 2% 裁剪。
     * 512 点时 trim = 10。
     * 可以过滤掉少量尖峰毛刺。
     */
    uint32_t trim = len / 50;

    if (trim < 2) {
        trim = 2;
    }

    if (trim > len / 4) {
        trim = len / 4;
    }

    uint16_t low_adc  = s_auto_sort_buf[trim];
    uint16_t high_adc = s_auto_sort_buf[len - 1 - trim];

    if (high_adc <= low_adc) {
        return 0.0f;
    }

    uint16_t robust_adc_pp = high_adc - low_adc;

    /*
     * 用原 meas->vpp 做比例换算。
     * 因为 meas->vpp 已经经过你的档位比例/校准换算。
     */
    float robust_vpp =
        meas->vpp * ((float)robust_adc_pp / (float)raw_adc_pp);

    return robust_vpp;
}

static VDiv_Index_t choose_vdiv_auto(const Measure_Result_t *meas,
                                     uint8_t channel)
{
    volatile uint16_t *buf = get_channel_buffer(channel);

    float auto_vpp = get_auto_vpp_robust(buf,
                                         AUTO_MEASURE_LEN,
                                         meas);

    if (auto_vpp <= 0.0f) {
        return VDIV_1V;
    }

    /*
     * 用抗毛刺后的 auto_vpp 判断档位。
     */
    if (auto_vpp <= AUTO_TO_0_01V_MAX_VPP) {
        return VDIV_0_01V;
    }

    if (auto_vpp <= AUTO_TO_0_1V_MAX_VPP) {
        return VDIV_0_1V;
    }

    return VDIV_1V;
}

static bool apply_vdiv_auto(const Measure_Result_t *meas, uint8_t channel)
{
    VDiv_Index_t cur = VDiv_GetIndex();
    VDiv_Index_t target = choose_vdiv_auto(meas, channel);

    if (target != cur) {
        VDiv_Set(target);
        return true;
    }

    return false;
}

static void auto_vdiv_once(uint8_t ch, Measure_Result_t *meas)
{
    /*
     * 1. 先切到 1V/div 粗测，避免一开始小档位饱和。
     */
    VDiv_Set(VDIV_1V);

    acquire_and_measure(meas, ch);  // 丢弃
    acquire_and_measure(meas, ch);  // 正式测

    /*
     * 2. 根据抗毛刺 Vpp 选择目标档。
     */
    VDiv_Index_t target = choose_vdiv_auto(meas, ch);

    if (target != VDiv_GetIndex()) {
        VDiv_Set(target);

        acquire_and_measure(meas, ch);  // 丢弃
        acquire_and_measure(meas, ch);  // 正式测
    }

    /*
     * 3. 在目标档下再判断一次。
     *    防止 1V 档下小信号测不准导致误判。
     */
    target = choose_vdiv_auto(meas, ch);

    if (target != VDiv_GetIndex()) {
        VDiv_Set(target);

        acquire_and_measure(meas, ch);  // 丢弃
        acquire_and_measure(meas, ch);  // 正式测
    }
}



static void apply_trigger_level_auto(const Measure_Result_t *meas)
{
    if (meas == NULL) {
        return;
    }

    Trigger_SetLevel(meas->vavg);
}



void Auto_SetTrig(void)
{
    Measure_Result_t meas;
    uint8_t ch = get_current_channel();

    if (!acquire_and_measure(&meas, ch)) {
        UI_UpdateTopBar("Auto Trig ERR", Waveform_GetVDiv(), g_phase_diff);
        return;
    }

    if (meas.vpp > 0.02f) {
        apply_trigger_level_auto(&meas);
    }

    UI_UpdateTopBar(SpeedControl_GetString(),
                    Waveform_GetVDiv(),
                    g_phase_diff);

    update_bottom_bar_for_channel(ch, &meas);
}

void Auto_SetVDiv(void)
{
    Measure_Result_t meas;
    uint8_t ch = get_current_channel();

    auto_vdiv_once(ch, &meas);

    UI_UpdateTopBar(SpeedControl_GetString(),
                    Waveform_GetVDiv(),
                    g_phase_diff);

    update_bottom_bar_for_channel(ch, &meas);
}

void Auto_SetSpeed(void)
{
    Measure_Result_t meas;
    uint8_t ch = get_current_channel();

    bool ok1 = auto_speed_once(ch, &meas);
    bool ok2 = false;

    /*
     * 连续两次 Auto Speed。
     * 第一次大致调到合适时基，
     * 第二次在更接近正确的时基下重新测频和调整。
     */
    if (ok1) {
        ok2 = auto_speed_once(ch, &meas);
    }

    UI_UpdateTopBar(SpeedControl_GetString(),
                    Waveform_GetVDiv(),
                    g_phase_diff);

    if (ok1 || ok2) {
        update_bottom_bar_for_channel(ch, &meas);
    }
}

static void auto_all_once(uint8_t ch, Measure_Result_t *meas)
{

    auto_speed_once(ch, meas);


    auto_vdiv_once(ch, meas);
}

void Auto_SetAll(void)
{
    Measure_Result_t meas;
    uint8_t ch = get_current_channel();

    /*
     * 连续执行两轮 AutoAll 核心流程。
     * 第一轮粗调，第二轮精调。
     */
    auto_all_once(ch, &meas);
    auto_all_once(ch, &meas);

    /*
     * 最后设置触发电平。
     * 触发电平必须放最后，因为 V/div 和 time/div 稳定后，
     * vavg 才更可靠。
     */
    if (meas.vpp > 0.02f) {
        apply_trigger_level_auto(&meas);
    }

    UI_UpdateTopBar(SpeedControl_GetString(),
                    Waveform_GetVDiv(),
                    g_phase_diff);

    update_bottom_bar_for_channel(ch, &meas);
}