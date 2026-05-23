#include "measure.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "calibration.h"


#define MIN_VPP_VALID       0.05f
#define MIN_FREQ_VALID      1.0f
#define MAX_FREQ_VALID      250000.0f   // 第一处：放宽到 250kHz
#define MAX_CROSSINGS       80        // 200kHz 时一帧内过零点较多
#define PHASE_FILTER_ALPHA  0.5f

#define ADC_MAX_CODE        4095
#define ADC_MID_CODE        2048
#define ADC_COUNTS_PER_DIV  512.0f        // 4096 / 8div = 512 count/div

static float g_sample_rate = 100000.0f;
static float g_vdiv = 1.0f;
static int32_t g_adc_zero_offset = ADC_MID_CODE;
static float g_phase_filtered = 0.0f;

void Measure_Init(float sample_rate_hz)
{
    g_sample_rate = sample_rate_hz;
}

void Measure_SetSampleRate(float sample_rate_hz)
{
    if (sample_rate_hz > 0.0f) {
        g_sample_rate = sample_rate_hz;
    }
}

void Measure_SetVDiv(float v_div)
{
    if (v_div > 0.0f) {
        g_vdiv = v_div;
    }
}

 static float adc_to_input_voltage(uint16_t adc_val)
{
     int32_t relative = (int32_t)adc_val - g_adc_zero_offset;
     return ((float)relative / ADC_COUNTS_PER_DIV) * g_vdiv;
 }

static float adc_delta_to_vpp(uint16_t adc_max, uint16_t adc_min)
{
    uint16_t delta = adc_max - adc_min;
    return ((float)delta / ADC_COUNTS_PER_DIV) * g_vdiv;
}

// ======================== 自校正零点偏移 ========================
void Measure_CalibrateZero(volatile uint16_t *buffer, uint32_t len)
{
    if (buffer == NULL || len == 0) return;

    uint64_t sum = 0;

    for (uint32_t i = 0; i < len; i++) {
        sum += buffer[i];
    }

    g_adc_zero_offset = (int32_t)(sum / len);
}

static float clamp_float(float x, float min_v, float max_v)
{
    if (x < min_v) return min_v;
    if (x > max_v) return max_v;
    return x;
}

static void sort_float_array(float *a, int n)
{
    for (int i = 1; i < n; i++) {
        float key = a[i];
        int j = i - 1;

        while (j >= 0 && a[j] > key) {
            a[j + 1] = a[j];
            j--;
        }

        a[j + 1] = key;
    }
}//插入排序

static void get_adc_max_min(volatile uint16_t *buffer,uint32_t len,uint16_t *adc_max,uint16_t *adc_min)
{
    *adc_max = buffer[0];
    *adc_min = buffer[0];

    for (uint32_t i = 1; i < len; i++) {
        uint16_t v = buffer[i];

        if (v > *adc_max) *adc_max = v;
        if (v < *adc_min) *adc_min = v;
    }
}

static void measure_amplitude(volatile uint16_t *buffer,uint32_t len,float *vmax,float *vmin,float *vpp, float *vavg)
{
    if (buffer == NULL || len == 0) return;

    uint16_t adc_max;
    uint16_t adc_min;

    get_adc_max_min(buffer, len, &adc_max, &adc_min);

    *vmax = adc_to_input_voltage(adc_max);
    *vmin = adc_to_input_voltage(adc_min);
    *vpp  = adc_delta_to_vpp(adc_max, adc_min);
    uint16_t adc_mid=(uint32_t)(adc_max+adc_min)*0.5f;
    *vavg = adc_mid*(3.3f/ADC_MAX_CODE);
}


// 提取上升沿过中点时间
static int extract_rising_edges_adc(volatile uint16_t *buf,uint32_t len,float threshold_adc,float hyst_adc, float *times, int max_count)
{
    if (buf == NULL || len < 2) return 0;

    int count = 0;

    float low_th  = threshold_adc - hyst_adc;
    float high_th = threshold_adc + hyst_adc;

    bool armed = false;

    if ((float)buf[0] < low_th) {
        armed = true;
    }

    for (uint32_t i = 1; i < len && count < max_count; i++) {
        float prev = (float)buf[i - 1];
        float curr = (float)buf[i];

        if (!armed) {
            if (curr < low_th) {
                armed = true;
            }
            continue;
        }

        if (prev < threshold_adc && curr >= threshold_adc) {
            float dy = curr - prev;
            float frac = 0.0f;

            if (fabsf(dy) > 1e-6f) {
                frac = (threshold_adc - prev) / dy;
            }

            frac = clamp_float(frac, 0.0f, 1.0f);

            float sample_index = (float)(i - 1) + frac;
            times[count++] = sample_index / g_sample_rate;

            armed = false;
        }

        if (curr > high_th) {
            armed = false;
        }
    }

    return count;
}

// 用周期中位数 + 异常周期剔除计算频率
static float measure_frequency_from_edges(float *times, int edge_count)
{
    if (edge_count < 2) return 0.0f;

    float periods[MAX_CROSSINGS];
    float sorted[MAX_CROSSINGS];

    int pcount = 0;

    for (int i = 1; i < edge_count && pcount < MAX_CROSSINGS; i++) {
        float p = times[i] - times[i - 1];

        if (p > 1e-9f) {
            periods[pcount] = p;
            sorted[pcount] = p;
            pcount++;
        }
    }

    if (pcount <= 0) return 0.0f;

    sort_float_array(sorted, pcount);

    float median = sorted[pcount / 2];

    if (median <= 1e-9f) return 0.0f;

    float sum = 0.0f;
    int valid = 0;

    for (int i = 0; i < pcount; i++) {
        float err = fabsf(periods[i] - median) / median;

        // 剔除漏触发、误触发导致的异常周期
        if (err < 0.35f) {
            sum += periods[i];
            valid++;
        }
    }

    if (valid <= 0) return 0.0f;

    float period = sum / (float)valid;

    if (period <= 1e-9f) return 0.0f;

    float freq = 1.0f / period;

    if (freq < MIN_FREQ_VALID || freq > MAX_FREQ_VALID) {
        return 0.0f;
    }

    return freq;
}

static float measure_frequency_adc(volatile uint16_t *buffer, uint32_t len)
{
    if (buffer == NULL || len < 10 || g_sample_rate <= 0.0f) {
        return 0.0f;
    }

    uint16_t adc_max;
    uint16_t adc_min;

    get_adc_max_min(buffer, len, &adc_max, &adc_min);

    uint16_t adc_pp = adc_max - adc_min;

    // 幅度太小，不测频率
    if (adc_pp < 30) {
        return 0.0f;
    }

    float threshold = ((float)adc_max + (float)adc_min) * 0.5f;

    // 自适应滞回：幅度越大，滞回越大
    float hyst = (float)adc_pp * 0.06f;
    hyst = clamp_float(hyst, 4.0f, 60.0f);

    float times[MAX_CROSSINGS];

    int n = extract_rising_edges_adc(buffer, len,threshold, hyst, times,MAX_CROSSINGS);

    return measure_frequency_from_edges(times, n);
}

// ======================== 稳定相位测量 ========================
static float measure_phase_stable(volatile uint16_t *ch1,  volatile uint16_t *ch2, uint32_t len)
{
    if (ch1 == NULL || ch2 == NULL || len < 10) {
        return 0.0f;
    }

    uint16_t max1, min1;
    uint16_t max2, min2;

    get_adc_max_min(ch1, len, &max1, &min1);
    get_adc_max_min(ch2, len, &max2, &min2);

    uint16_t pp1 = max1 - min1;
    uint16_t pp2 = max2 - min2;

    if (pp1 < 30 || pp2 < 30) {
        return 0.0f;
    }

    float threshold1 = ((float)max1 + (float)min1) * 0.5f;
    float threshold2 = ((float)max2 + (float)min2) * 0.5f;

    float hyst1 = clamp_float((float)pp1 * 0.06f, 4.0f, 60.0f);
    float hyst2 = clamp_float((float)pp2 * 0.06f, 4.0f, 60.0f);

    float t1[MAX_CROSSINGS];
    float t2[MAX_CROSSINGS];

    int n1 = extract_rising_edges_adc(ch1, len, threshold1, hyst1, t1, MAX_CROSSINGS);
    int n2 = extract_rising_edges_adc(ch2, len, threshold2, hyst2, t2, MAX_CROSSINGS);

    if (n1 < 2 || n2 < 2) {
        return 0.0f;
    }

    float freq = measure_frequency_from_edges(t1, n1);

    if (freq <= 0.0f) {
        return 0.0f;
    }

    float period = 1.0f / freq;

    float phase_list[MAX_CROSSINGS];
    int phase_count = 0;

    for (int i = 0; i < n1 && phase_count < MAX_CROSSINGS; i++) {
        float ref_t = t1[i];
        float best_dt = 1e9f;

        for (int j = 0; j < n2; j++) {
            float dt = t2[j] - ref_t;

            while (dt >  period * 0.5f) dt -= period;
            while (dt < -period * 0.5f) dt += period;

            if (fabsf(dt) < fabsf(best_dt)) {
                best_dt = dt;
            }
        }

        if (fabsf(best_dt) < period * 0.5f) {
            phase_list[phase_count++] = best_dt / period * 360.0f;
        }
    }

    if (phase_count <= 0) {
        return 0.0f;
    }

    sort_float_array(phase_list, phase_count);

    return phase_list[phase_count / 2];
}

// ======================== 相位一阶低通滤波 ========================
static float phase_low_pass(float new_phase)
{
    static bool first_run = true;

    if (first_run) {
        g_phase_filtered = new_phase;
        first_run = false;
    } else {
        float diff = new_phase - g_phase_filtered;

        while (diff > 180.0f) diff -= 360.0f;
        while (diff < -180.0f) diff += 360.0f;

        g_phase_filtered += PHASE_FILTER_ALPHA * diff;

        while (g_phase_filtered > 180.0f) g_phase_filtered -= 360.0f;
        while (g_phase_filtered < -180.0f) g_phase_filtered += 360.0f;
    }

    return g_phase_filtered;
}

// ======================== 单通道测量 ========================
void Measure_Channel(volatile uint16_t *buffer, uint32_t len, Measure_Result_t *result, uint8_t channel)
{
    if (result == NULL) return;

    if (buffer == NULL || len < 10) {
        result->valid = false;
        return;
    }

    memset(result, 0, sizeof(Measure_Result_t));

    measure_amplitude(buffer,  len,  &result->vmax, &result->vmin, &result->vpp, &result->vavg);

    if (result->vpp < MIN_VPP_VALID) {
        result->valid = false;
        result->freq = 0.0f;
        result->period = 0.0f;
        return;
    }

    result->freq = measure_frequency_adc(buffer, len);
    result->period = (result->freq > 0.0f) ? (1.0f / result->freq) : 0.0f;
    result->phase_diff = 0.0f;
    result->valid = (result->freq > 0.0f);

    const Channel_Calib_t *cal = Calib_GetChannel(channel);

    if (cal->valid) {
        result->vpp  = Calib_ApplyVoltage(channel, result->vpp);
        result->vmax = Calib_ApplyVoltage(channel, result->vmax);
        result->vmin = Calib_ApplyVoltage(channel, result->vmin);
        result->vavg = Calib_ApplyVoltage(channel, result->vavg);
        result->freq = Calib_ApplyFreq(channel, result->freq);

        if (result->freq > 0.0f) {
            result->period = 1.0f / result->freq;
        }
    }
}

// ======================== 双通道测量 ========================
void Measure_DualChannel(volatile uint16_t *ch1,volatile uint16_t *ch2,uint32_t len, Measure_Result_t *result)
{
    if (result == NULL) return;

    if (ch1 == NULL || ch2 == NULL || len < 10) {
        result->valid = false;
        return;
    }

    memset(result, 0, sizeof(Measure_Result_t));

    measure_amplitude(ch1,len,&result->vmax,&result->vmin,&result->vpp,&result->vavg);

    if (result->vpp < MIN_VPP_VALID) {
        result->valid = false;
        result->freq = 0.0f;
        result->period = 0.0f;
        result->phase_diff = 0.0f;
        return;
    }

    result->freq = measure_frequency_adc(ch1, len);
    result->period = (result->freq > 0.0f) ? 1.0f / result->freq : 0.0f;

    float raw_phase = measure_phase_stable(ch1, ch2, len);
    result->phase_diff = phase_low_pass(raw_phase);

    result->valid = (result->freq > 0.0f);

    const Channel_Calib_t *cal1 = Calib_GetChannel(0);

    if (cal1->valid) {
        result->vmax = Calib_ApplyVoltage(0, result->vmax);
        result->vmin = Calib_ApplyVoltage(0, result->vmin);
        result->vpp  = Calib_ApplyVoltage(0, result->vpp);
        result->vavg = Calib_ApplyVoltage(0, result->vavg);
        result->freq = Calib_ApplyFreq(0, result->freq);

        if (result->freq > 0.0f) {
            result->period = 1.0f / result->freq;
        }
    }
}
float SpeedControl_GetSampleRate(){
    return g_sample_rate;
}