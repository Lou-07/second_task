#include "speed_control.h"
#include "ti_msp_dl_config.h"
#include "adc_wave.h"
#include "measure.h"       // Measure_SetSampleRate
#include "reveal_wave.h"   // UI_UpdateTopBar 等
#include <math.h>
#include <stdio.h>

#define ENCODER_MAX_POS     1000   // 默认编码器位置最大值
#define STEP_MULTIPLIER_DEFAULT     1    // 默认每脉冲步进倍数

static uint32_t g_timer_clock_hz = 32000000;   // 定时器时钟频率
static uint32_t g_load_10us;              // 20µs/div 对应的装载值
static uint32_t g_load_0_2s;
static int32_t g_encoder_pos = 500;       // 当前编码器位置
static int32_t g_encoder_max_pos = ENCODER_MAX_POS;
static int32_t g_step_multiplier = STEP_MULTIPLIER_DEFAULT;

static char g_speed_string[12] = "0.2ms"; 


static void calculate_boundary_loads(void) {
    g_load_10us  = (g_timer_clock_hz / 2000000UL) - 1;
    // 0.2s/div → 10ms采样间隔 → 装载值 = (时钟频率 * 0.01) - 1
    g_load_0_2s  = (uint32_t)(g_timer_clock_hz * 0.01f) - 1;
}

static uint32_t map_position_to_load(int32_t pos) {
    if (pos < 0) pos = 0;
    if (pos > g_encoder_max_pos) pos = g_encoder_max_pos;
    
    float t = (float)pos / (float)g_encoder_max_pos;
    float log_min = logf((float)g_load_10us);
    float log_max = logf((float)g_load_0_2s);
    float log_load = log_min + t * (log_max - log_min);
    
    uint32_t load = (uint32_t)(expf(log_load) + 0.5f);
    
    if (load < g_load_10us)  load = g_load_10us;
    if (load > g_load_0_2s)  load = g_load_0_2s;
    
    return load;
}// 对数映射：位置 → 装载值

// 根据装载值生成速度字符串
static void update_speed_string(uint32_t load) {
    float sample_interval = (float)(load + 1) / (float)g_timer_clock_hz;
    float time_per_div = sample_interval * 20.0f;   // 20点/div
    
    if (time_per_div < 1e-6f) {
        sprintf(g_speed_string, "%.0fns", time_per_div * 1e9f);
    } else if (time_per_div < 1e-3f) {
        sprintf(g_speed_string, "%.0fus", time_per_div * 1e6f);
    } else if (time_per_div < 0.5f) {
        sprintf(g_speed_string, "%.1fms", time_per_div * 1e3f);
    } else {
        sprintf(g_speed_string, "%.2fs", time_per_div);
    }
}

static void apply_load_value(uint32_t load) {
    
    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_TimerG_stopCounter(TIMER_1_INST);
    DL_TimerG_setLoadValue(TIMER_0_INST, load);
    DL_TimerG_setLoadValue(TIMER_1_INST, load);
    DL_TimerG_startCounter(TIMER_0_INST);
    DL_TimerG_startCounter(TIMER_1_INST);

    float sample_rate = (float)g_timer_clock_hz / (float)(load + 1);
    Measure_SetSampleRate(sample_rate);
    

    update_speed_string(load);
}

// ======================== 公共接口 ========================
void SpeedControl_Init(uint32_t timer_clock_hz) {
    g_timer_clock_hz = timer_clock_hz;
    calculate_boundary_loads();
    
    g_encoder_pos = g_encoder_max_pos / 2;
    uint32_t initial_load = map_position_to_load(g_encoder_pos);
    apply_load_value(initial_load);
}

void SpeedControl_Update(int32_t delta) {
    if (delta == 0) return;
    
    // 应用步进倍数
    int32_t step = delta * g_step_multiplier;
    g_encoder_pos += step;
    
    if (g_encoder_pos < 0) g_encoder_pos = 0;
    if (g_encoder_pos > g_encoder_max_pos) g_encoder_pos = g_encoder_max_pos;
    
    uint32_t new_load = map_position_to_load(g_encoder_pos);
    apply_load_value(new_load);
}

const char* SpeedControl_GetString(void) {
    return g_speed_string;
}


void SpeedControl_SetPositionRange(int32_t max_pos) {
    if (max_pos < 10) max_pos = 10;
    g_encoder_max_pos = max_pos;

    if (g_encoder_pos > g_encoder_max_pos) g_encoder_pos = g_encoder_max_pos;
}

void SpeedControl_SetStepMultiplier(int32_t multiplier) {
    if (multiplier < 1) multiplier = 1;
    g_step_multiplier = multiplier;
}
void SpeedControl_SetTimeDiv(float time_per_div) {
 
    if (time_per_div < 0.000005f)  time_per_div = 0.000005f;
    if (time_per_div > 0.2f)      time_per_div = 0.2f;

    // 计算对应的理想装载值
    uint32_t target_load = (uint32_t)((time_per_div / 20.0f) * (float)g_timer_clock_hz) - 1;//20采样点
    if (target_load < g_load_10us) target_load = g_load_10us;
    if (target_load > g_load_0_2s) target_load = g_load_0_2s;

    float log_target = logf((float)target_load);
    float log_min    = logf((float)g_load_10us);
    float log_max    = logf((float)g_load_0_2s);
    float t = (log_target - log_min) / (log_max - log_min);
    int32_t pos = (int32_t)(t * (float)g_encoder_max_pos + 0.5f);

    if (pos < 0) pos = 0;
    if (pos > g_encoder_max_pos) pos = g_encoder_max_pos;

    g_encoder_pos = pos;
    apply_load_value(target_load);
}