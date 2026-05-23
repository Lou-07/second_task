#ifndef CALIBRATION_H
#define CALIBRATION_H

#include <stdint.h>
#include <stdbool.h>

/* ---------- 校准系数存储的魔数 ---------- */
#define CALIB_MAGIC_NUMBER  0xCA110B00

/* ---------- 模拟开关通道枚举 ---------- */
typedef enum {
    MUX_MODE_EXT = 0,       /* 外部被测信号输入 */
    MUX_MODE_CALIB          /* 内部校准信号输入 */
} Mux_Mode_t;

/* ---------- 单通道校准系数 ---------- */
typedef struct {
    int32_t adc_zero_offset;        /* ADC 零点偏移（码值） */
    float   voltage_gain;           /* 电压增益校验系数 */
    float   freq_gain;              /* 频率增益校验系数 */
    bool    valid;                  /* 本通道系数是否有效 */
} Channel_Calib_t;

/* ---------- 双通道校准总结构 ---------- */
typedef struct {
    Channel_Calib_t ch1;            /* 通道1 校准系数 */
    Channel_Calib_t ch2;            /* 通道2 校准系数 */
    uint32_t magic;                 /* 魔数，用于判断 Flash 数据有效性 */
    bool    overall_valid;          /* 全局有效标志（至少一个通道有效） */
} Calib_Data_t;

/* ======================== 公共接口 ======================== */

/**
 * @brief 初始化校准模块
 *        从 Flash 中加载校准系数，若无效则使用默认值（增益=1.0）
 */
void Calib_Init(void);

/**
 * @brief 执行完整的自校正流程
 *        自动切换内部校准信号，对 CH1 和 CH2 分别进行
 *        电压增益和频率增益的校准，并将结果写入 Flash。
 * @return true: 至少一个通道校准成功, false: 双通道均失败
 */
bool Calib_Perform(void);

/**
 * @brief 获取指定通道的校准系数（只读）
 * @param ch 通道号 (0 = CH1, 1 = CH2)
 * @return 指向对应通道校准系数的常量指针
 */
const Channel_Calib_t *Calib_GetChannel(uint8_t ch);

/**
 * @brief 对原始电压值应用该通道的电压校准系数
 * @param ch           通道号 (0 或 1)
 * @param raw_voltage  未经校准的电压值 (V)
 * @return 校准后的电压值 (V)
 */
float Calib_ApplyVoltage(uint8_t ch, float raw_voltage);

/**
 * @brief 对原始频率值应用该通道的频率校准系数
 * @param ch        通道号 (0 或 1)
 * @param raw_freq  未经校准的频率值 (Hz)
 * @return 校准后的频率值 (Hz)
 */
float Calib_ApplyFreq(uint8_t ch, float raw_freq);

/**
 * @brief 查询全局校准是否有效
 * @return true: 至少有一个通道的系数有效
 */
bool Calib_IsValid(void);

/**
 * @brief 初始化模拟开关控制引脚（设置为外部输入模式）
 */
void Mux_Init(void);

/**
 * @brief 切换模拟开关的测量通道
 * @param mode MUX_MODE_EXT 或 MUX_MODE_CALIB
 */
void Mux_SetMode(Mux_Mode_t mode);

#endif /* CALIBRATION_H */