#include "fft.h"
#include "arm_math.h"
#include "adc_wave.h"
#include "tigger.h"
#include "reveal_wave.h"
#include "measure.h"
#include "speed_control.h"

#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>


#ifndef PI
#define PI 3.14159265358979323846f
#endif

#define FFT_MIN_PEAK_MAG         5.0f        // ADC count，峰值太小认为无效
#define FFT_HARMONIC_SEARCH_W    3           // 谐波搜索范围 ±3 bin
#define FFT_SEARCH_START_BIN     1           // 从 bin1 开始


static arm_rfft_fast_instance_f32 g_fft_instance;

static float32_t g_fft_input[FFT_SIZE];
static float32_t g_fft_output[FFT_SIZE];

static float32_t g_fft_mag[FFT_SIZE_HALF];//幅度频谱
static float32_t g_fft_mag_avg[FFT_SIZE_HALF];//平均后的幅度
static float32_t g_fft_mag_norm[FFT_SIZE_HALF];//归一化

static float32_t g_hann_window[FFT_SIZE];
static float32_t g_window_sum = 0.0f;

static FFT_Result_t g_fft_result;

static bool g_fft_inited = false;//初始化
static bool g_first_frame = true;//第一帧直接复制，不与上一帧平均

static float g_last_sample_rate = 0.0f;
static uint8_t g_last_channel = 0xFF;
static bool g_fft_mode = false;

extern volatile uint8_t adc_data1_ready;
extern volatile uint8_t adc_data2_ready;
extern volatile bool g_trigger_enabled;
extern volatile uint16_t ch1_buffer[];
extern volatile uint16_t ch2_buffer[];
#define FFT_PHASE_ALPHA       0.5f    // 越小越稳，越大越快
#define FFT_PHASE_MIN_MAG2    1000.0f  // 幅度太小则认为无效

static float g_phase_cross_re_avg = 0.0f;
static float g_phase_cross_im_avg = 0.0f;
static bool  g_phase_cross_first = true;
static uint32_t g_last_phase_bin = 0;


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
    return (channel == 0) ? ch1_buffer : ch2_buffer;
}

 static void fft_reset_average(void)
{
     memset(g_fft_mag_avg, 0, sizeof(g_fft_mag_avg));
     memset(g_fft_mag_norm, 0, sizeof(g_fft_mag_norm));
    g_first_frame = true;
 }//清除频谱（换挡，扫描速度等）

static float clamp_float(float x, float min_v, float max_v)
{
    if (x < min_v) return min_v;
    if (x > max_v) return max_v;
    return x;
}


static bool fft_acquire_data(uint8_t channel)
{
    bool old_trigger = g_trigger_enabled;
    g_trigger_enabled = false;
    ADC_StopSampling();
    adc_data1_ready = 0;
    adc_data2_ready = 0;

    ADC_StartSampling();
    if (channel == 0) {
        while (!adc_data1_ready) {
        }
    } else {
        while (!adc_data2_ready) {
        }
    }
    ADC_StopSampling();

    volatile uint16_t *buffer = get_channel_buffer(channel);


    float32_t mean = 0.0f;
    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        mean += (float32_t)buffer[i];
    }

    mean /= (float32_t)FFT_SIZE;
    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        float32_t x = (float32_t)buffer[i] - mean;
        g_fft_input[i] = x * g_hann_window[i];
    }//去直流+hann

    adc_data1_ready = 0;
    adc_data2_ready = 0;

    g_trigger_enabled = old_trigger;
    ADC_StartSampling();

    return true;
}

static void fft_compute_magnitude(void)
{
    arm_rfft_fast_f32(&g_fft_instance, g_fft_input, g_fft_output, 0);

    /*CMSIS arm_rfft_fast_f32 输出格式：
     *output[0] = DC 实部
     * output[1] = Nyquist 实部
     * output[2], output[3] = bin1 实部/虚部
     * output[4], output[5] = bin2 实部/虚部
     * 所以不能直接对 g_fft_output 调 arm_cmplx_mag_f32 算全部。
     */

    g_fft_mag[0] = fabsf(g_fft_output[0]) / g_window_sum;
    g_fft_mag[0] = 0.0f;//去过直流，应该接近0

    for (uint32_t k = 1; k < FFT_SIZE_HALF; k++) {
        float32_t re = g_fft_output[2 * k];//实部
        float32_t im = g_fft_output[2 * k + 1];//虚部
        float32_t mag = sqrtf(re * re + im * im);

        mag = 2.0f * mag / g_window_sum;
         /*
         * 单边谱幅值修正：
         * 乘 2 是因为实数 FFT 的正负频率能量合并。
         * 除以 window_sum 是 Hann 窗幅值补偿。
         *
         * 结果单位大约是 ADC count 幅度。
         */

        g_fft_mag[k] = mag;

    }

    if (g_first_frame) {
        memcpy(g_fft_mag_avg, g_fft_mag, sizeof(g_fft_mag));
        g_first_frame = false;
    }//第一帧多帧平均
    else {
        for (uint32_t i = 0; i < FFT_SIZE_HALF; i++) {
            g_fft_mag_avg[i] =(1.0f - FFT_AVG_ALPHA) * g_fft_mag_avg[i] + FFT_AVG_ALPHA * g_fft_mag[i];
        }
    }//不是第一帧按平均系数平均，频谱不乱跳

    // 归一化，给显示用
    float32_t avg_max = 0.0f;

    for (uint32_t i = 1; i < FFT_SIZE_HALF; i++) {
        if (g_fft_mag_avg[i] > avg_max) {
            avg_max = g_fft_mag_avg[i];
        }
    }//最大化为1

    if (avg_max > 0.000001f) {
        for (uint32_t i = 0; i < FFT_SIZE_HALF; i++) {
            g_fft_mag_norm[i] = g_fft_mag_avg[i] / avg_max;

            if (g_fft_mag_norm[i] > 1.0f) {
                g_fft_mag_norm[i] = 1.0f;
            }//浮点运算舍去小数误差
        }
    } else {
        memset(g_fft_mag_norm, 0, sizeof(g_fft_mag_norm));
    }
}


static float fft_peak_delta(uint32_t k)
{
    if (k == 0 || k >= FFT_SIZE_HALF - 1) {
        return 0.0f;
    }

    float32_t y1 = g_fft_mag_avg[k - 1];
    float32_t y2 = g_fft_mag_avg[k];
    float32_t y3 = g_fft_mag_avg[k + 1];

    float32_t denom = y1 - 2.0f * y2 + y3;//计算分母（二次曲线拟合的判别式）

    if (fabsf(denom) < 1e-12f) {
        return 0.0f;
    }//三点共线

    float32_t delta = 0.5f * (y1 - y3) / denom;

    return clamp_float(delta, -0.5f, 0.5f);
}

static float fft_peak_mag_interp(uint32_t k, float delta)
{
    if (k == 0 || k >= FFT_SIZE_HALF - 1) {
        return g_fft_mag_avg[k];
    }

    float32_t y1 = g_fft_mag_avg[k - 1];
    float32_t y2 = g_fft_mag_avg[k];
    float32_t y3 = g_fft_mag_avg[k + 1];

    return y2 - 0.25f * (y1 - y3) * delta;
}


static uint32_t fft_find_local_peak(uint32_t center_bin, uint32_t range)
{
    uint32_t start = 1;
    uint32_t end = FFT_SIZE_HALF - 1;

    if (center_bin > range) {
        start = center_bin - range;
    }

    if (center_bin + range < FFT_SIZE_HALF - 1) {
        end = center_bin + range;
    }

    uint32_t best_idx = start;
    float32_t best_mag = g_fft_mag_avg[start];

    for (uint32_t i = start + 1; i <= end; i++) {
        if (g_fft_mag_avg[i] > best_mag) {
            best_mag = g_fft_mag_avg[i];
            best_idx = i;
        }
    }

    return best_idx;
}//谐波+-3bin



static void fft_detect_harmonics(float sample_rate)
{
    memset(&g_fft_result, 0, sizeof(g_fft_result));
    g_fft_result.valid = false;

    if (sample_rate <= 0.0f) {
        return;
    }

    uint32_t peak_idx = FFT_SEARCH_START_BIN;
    float32_t peak_mag = g_fft_mag_avg[peak_idx];

    for (uint32_t i = FFT_SEARCH_START_BIN + 1; i < FFT_SIZE_HALF; i++) {
        if (g_fft_mag_avg[i] > peak_mag) {
            peak_mag = g_fft_mag_avg[i];
            peak_idx = i;
        }
    }//基波


    if (peak_mag < FFT_MIN_PEAK_MAG) {
        return;
    }   // 峰值太小，认为 FFT 无效

    //******对基波做抛物线插值，提高频率显示精度
    float delta = fft_peak_delta(peak_idx);

    float fundamental_freq =((float)peak_idx + delta) * sample_rate / (float)FFT_SIZE;//（bin+插值偏移）*Fs/N

    float fundamental_mag = fft_peak_mag_interp(peak_idx, delta);

    g_fft_result.valid = true;
    g_fft_result.fundamental_bin = (uint16_t)peak_idx;
    g_fft_result.fundamental_freq = fundamental_freq;
    g_fft_result.fundamental_mag = fundamental_mag;


    g_fft_result.harmonic_count = 0;

    // 搜索 2 次到 N 次谐波
    for (uint8_t h = 2; h <= FFT_MAX_HARMONICS + 1; h++) {
        float target_freq = fundamental_freq * (float)h;

        if (target_freq >= sample_rate * 0.5f) {
            break;
        }// 超过奈奎斯特频率 Fs/2，不能分析,会混叠

        uint32_t target_bin =(uint32_t)((target_freq * (float)FFT_SIZE / sample_rate) + 0.5f);

        if (target_bin <= 0 || target_bin >= FFT_SIZE_HALF) {
            break;
        }

        uint32_t local_idx = fft_find_local_peak(target_bin, FFT_HARMONIC_SEARCH_W);

        float h_delta = fft_peak_delta(local_idx);
        float h_mag = fft_peak_mag_interp(local_idx, h_delta);

        uint8_t idx = g_fft_result.harmonic_count;

        g_fft_result.harmonic_freq[idx] = target_freq;//谐波频率直接用整数倍基波

        // 谐波幅值用目标附近实际峰值
        g_fft_result.harmonic_mag[idx] = h_mag;

        g_fft_result.harmonic_count++;

        if (g_fft_result.harmonic_count >= FFT_MAX_HARMONICS) {
            break;
        }
    }
}



const FFT_Result_t *FFT_Analyze(float sample_rate)
{
    if (!g_fft_inited) {
        FFT_Init();
    }

    uint8_t ch = get_current_channel();


    if (fabsf(sample_rate - g_last_sample_rate) > 1.0f || ch != g_last_channel) {
        fft_reset_average();
        g_last_sample_rate = sample_rate;
        g_last_channel = ch;
    }//如果采样率或通道变了，之前的平均频谱不能继续用，混叠

    bool ok = fft_acquire_data(ch);

    if (!ok) {
        memset(&g_fft_result, 0, sizeof(g_fft_result));
        g_fft_result.valid = false;
        return &g_fft_result;
    }

    fft_compute_magnitude();
    fft_detect_harmonics(sample_rate);

    return &g_fft_result;
}

const float *FFT_GetMagnitude(void)
{
    return g_fft_mag_avg;
}

const float *FFT_GetNormalizedMag(void)
{
    return g_fft_mag_norm;
}

void FFT_Init(void)
{
    arm_rfft_fast_init_f32(&g_fft_instance, FFT_SIZE);

    g_window_sum = 0.0f;

    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        g_hann_window[i] =0.5f * (1.0f - arm_cos_f32(2.0f * PI * (float32_t)i / (float32_t)(FFT_SIZE - 1)));

        g_window_sum += g_hann_window[i];
    }

    memset(g_fft_input, 0, sizeof(g_fft_input));
    memset(g_fft_output, 0, sizeof(g_fft_output));
    memset(g_fft_mag, 0, sizeof(g_fft_mag));
    memset(&g_fft_result, 0, sizeof(g_fft_result));

    FFT_ResetAverage();
    g_fft_inited=true;
}

 void FFT_ResetAverage(void)
 {
     fft_reset_average();
 }


bool FFT_IsMode(void)
{
    return g_fft_mode;
}

void FFT_ToggleMode(void)
{
    g_fft_mode = !g_fft_mode;

    FFT_ResetAverage();
    Waveform_ResetFFTNoClear();

    UI_ClearWaveformArea();

    if (g_fft_mode) {
  
        UI_UpdateTopBar("FFT", Waveform_GetVDiv(), 0.0f);
    } else {

        UI_UpdateTopBar(SpeedControl_GetString(), Waveform_GetVDiv(), 0.0f);
    }
}

static void fft_make_input_from_buffer(volatile uint16_t *buffer)
{
    float32_t mean = 0.0f;

    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        mean += (float32_t)buffer[i];
    }

    mean /= (float32_t)FFT_SIZE;

    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        float32_t x = (float32_t)buffer[i] - mean;
        g_fft_input[i] = x * g_hann_window[i];
    }
}

static uint32_t fft_find_peak_bin_from_output(void)
{
    uint32_t peak_bin = FFT_SEARCH_START_BIN;
    float32_t peak_mag2 = 0.0f;

    for (uint32_t k = FFT_SEARCH_START_BIN; k < FFT_SIZE_HALF; k++) {
        float32_t re = g_fft_output[2 * k];
        float32_t im = g_fft_output[2 * k + 1];

        float32_t mag2 = re * re + im * im;

        if (mag2 > peak_mag2) {
            peak_mag2 = mag2;
            peak_bin = k;
        }
    }

    return peak_bin;
}

static float wrap_phase_180(float phase)
{
    while (phase > 180.0f) {
        phase -= 360.0f;
    }

    while (phase < -180.0f) {
        phase += 360.0f;
    }

    return phase;
}

float FFT_MeasurePhaseDiff_Stable(volatile uint16_t *ch1,volatile uint16_t *ch2,uint32_t len,bool *valid)
{
    if (valid != NULL) {
        *valid = false;
    }

    if (ch1 == NULL || ch2 == NULL || len < FFT_SIZE) {
        return 0.0f;
    }

    if (!g_fft_inited) {
        FFT_Init();
    }

    /*
     * 1. CH1 做 FFT，找基波 bin
     */
    fft_make_input_from_buffer(ch1);

    arm_rfft_fast_f32(&g_fft_instance,
                      g_fft_input,
                      g_fft_output,
                      0);

    uint32_t peak_bin = fft_find_peak_bin_from_output();

    if (peak_bin == 0 || peak_bin >= FFT_SIZE_HALF) {
        return 0.0f;
    }

    /*
     * 如果基波 bin 变了，清掉相位滤波，防止旧相位拖尾
     */
    if (peak_bin != g_last_phase_bin) {
        g_last_phase_bin = peak_bin;
        g_phase_cross_first = true;
    }

    /*
     * 保存 CH1 在基波 bin 附近的数据
     * 用 k-1, k, k+1 三个 bin 求和，可以减小泄漏造成的抖动
     */
    float32_t ch1_re[3];
    float32_t ch1_im[3];
    uint32_t bin_list[3];

    bin_list[0] = (peak_bin > 1) ? (peak_bin - 1) : peak_bin;
    bin_list[1] = peak_bin;
    bin_list[2] = (peak_bin < FFT_SIZE_HALF - 1) ? (peak_bin + 1) : peak_bin;

    for (uint32_t i = 0; i < 3; i++) {
        uint32_t k = bin_list[i];

        ch1_re[i] = g_fft_output[2 * k];
        ch1_im[i] = g_fft_output[2 * k + 1];
    }

    /*
     * 2. CH2 做 FFT
     */
    fft_make_input_from_buffer(ch2);

    arm_rfft_fast_f32(&g_fft_instance,
                      g_fft_input,
                      g_fft_output,
                      0);

    /*
     * 3. 计算 cross spectrum:
     *
     * cross = X2 * conj(X1)
     *
     * X1 = re1 + j im1
     * X2 = re2 + j im2
     *
     * cross_re = re2 * re1 + im2 * im1
     * cross_im = im2 * re1 - re2 * im1
     */
    float32_t cross_re = 0.0f;
    float32_t cross_im = 0.0f;
    float32_t mag2_sum = 0.0f;

    for (uint32_t i = 0; i < 3; i++) {
        uint32_t k = bin_list[i];

        float32_t re1 = ch1_re[i];
        float32_t im1 = ch1_im[i];

        float32_t re2 = g_fft_output[2 * k];
        float32_t im2 = g_fft_output[2 * k + 1];

        cross_re += re2 * re1 + im2 * im1;
        cross_im += im2 * re1 - re2 * im1;

        mag2_sum += re1 * re1 + im1 * im1 + re2 * re2 + im2 * im2;
    }

    /*
     * 幅度太小，不计算相位
     */
    if (mag2_sum < FFT_PHASE_MIN_MAG2) {
        return 0.0f;
    }

    /*
     * 4. 对 cross 的 real/imag 做低通，不直接对角度做低通
     */
    if (g_phase_cross_first) {
        g_phase_cross_re_avg = cross_re;
        g_phase_cross_im_avg = cross_im;
        g_phase_cross_first = false;
    } else {
        g_phase_cross_re_avg =
            (1.0f - FFT_PHASE_ALPHA) * g_phase_cross_re_avg
            + FFT_PHASE_ALPHA * cross_re;

        g_phase_cross_im_avg =
            (1.0f - FFT_PHASE_ALPHA) * g_phase_cross_im_avg
            + FFT_PHASE_ALPHA * cross_im;
    }

    /*
     * 5. 最后再 atan2 得到相位差
     */
    float phase =
        atan2f(g_phase_cross_im_avg, g_phase_cross_re_avg) * 180.0f / PI;

    phase = wrap_phase_180(phase);

    if (valid != NULL) {
        *valid = true;
    }

    return phase;
}
bool FFT_UpdateDisplay(void)
{
    if (!FFT_IsMode()) {
        return false;
    }

    float fs = SpeedControl_GetSampleRate();

    const FFT_Result_t *fft_res = FFT_Analyze(fs);

    Waveform_DrawFFT_NoClear(fft_res, fs);

    return true;
}