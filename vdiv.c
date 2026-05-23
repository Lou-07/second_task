#include "vdiv.h"
#include "ti_msp_dl_config.h"
#include "reveal_wave.h"     // Waveform_SetVDiv, UI_UpdateTopBar
#include "measure.h"         // Measure_SetVDiv

static VDiv_Index_t g_vdiv_index = VDIV_1V;

static void VDiv_SetHardware(VDiv_Index_t index)
{
    switch (index) {
        case VDIV_1V:
            DL_GPIO_setPins(Output_REDUCE_A0_PORT, Output_REDUCE_A0_PIN);
            DL_GPIO_clearPins(Output_REDUCE_A1_PORT, Output_REDUCE_A1_PIN);
            DL_GPIO_clearPins(Output_OPA_A0_PORT, Output_OPA_A0_PIN);
            DL_GPIO_clearPins(Output_OPA_A1_PORT, Output_OPA_A1_PIN);
            DL_GPIO_setPins(Output_REDUCE2_A0_PORT, Output_REDUCE2_A0_PIN);
            DL_GPIO_clearPins(Output_REDUCE2_A1_PORT, Output_REDUCE2_A1_PIN);
            DL_GPIO_clearPins(Output_OPA2_A0_PORT, Output_OPA2_A0_PIN);
            DL_GPIO_clearPins(Output_OPA2_A1_PORT, Output_OPA2_A1_PIN);
            break;
        case VDIV_0_1V:
            DL_GPIO_clearPins(Output_REDUCE_A0_PORT, Output_REDUCE_A0_PIN);
            DL_GPIO_clearPins(Output_REDUCE_A1_PORT, Output_REDUCE_A1_PIN);
            DL_GPIO_clearPins(Output_OPA_A0_PORT, Output_OPA_A0_PIN);
            DL_GPIO_clearPins(Output_OPA_A1_PORT, Output_OPA_A1_PIN);
            DL_GPIO_clearPins(Output_REDUCE2_A0_PORT, Output_REDUCE2_A0_PIN);
            DL_GPIO_clearPins(Output_REDUCE2_A1_PORT, Output_REDUCE2_A1_PIN);
            DL_GPIO_clearPins(Output_OPA2_A0_PORT, Output_OPA2_A0_PIN);
            DL_GPIO_clearPins(Output_OPA2_A1_PORT, Output_OPA2_A1_PIN);
            break;
        case VDIV_0_01V:
            DL_GPIO_clearPins(Output_REDUCE_A0_PORT, Output_REDUCE_A0_PIN);
            DL_GPIO_clearPins(Output_REDUCE_A1_PORT, Output_REDUCE_A1_PIN);
            DL_GPIO_clearPins(Output_OPA_A0_PORT, Output_OPA_A0_PIN);
            DL_GPIO_setPins(Output_OPA_A1_PORT, Output_OPA_A1_PIN);
            DL_GPIO_clearPins(Output_REDUCE2_A0_PORT, Output_REDUCE2_A0_PIN);
            DL_GPIO_clearPins(Output_REDUCE2_A1_PORT, Output_REDUCE2_A1_PIN);
            DL_GPIO_clearPins(Output_OPA2_A0_PORT, Output_OPA2_A0_PIN);
            DL_GPIO_setPins(Output_OPA2_A1_PORT, Output_OPA2_A1_PIN);
            break;
        default:
            break;
    }
    
    // 短暂延时，等待模拟开关稳定
    for (volatile int i = 0; i < 1000; i++);
}

// ======================== 公共接口 ========================

void VDiv_Init(void)
{
    VDiv_SetHardware(VDIV_1V);
    
    Waveform_SetVDiv(1.0f);
    Measure_SetVDiv(1.0f);
    
    g_vdiv_index = VDIV_1V;
}

void VDiv_Down(void)
{
    if (g_vdiv_index < VDIV_COUNT - 1) {
        g_vdiv_index++;
    } 
    VDiv_Set(g_vdiv_index);
}

void VDiv_Up(void)
{
    if (g_vdiv_index > 0) {
        g_vdiv_index--;
    }
    VDiv_Set(g_vdiv_index);
}

void VDiv_Set(VDiv_Index_t index)
{
    g_vdiv_index = index;
    
    VDiv_SetHardware(index);

    float vdiv_value;
    switch (index) {
        case VDIV_1V:    vdiv_value = 1.0f;   break;
        case VDIV_0_1V:  vdiv_value = 0.1f;   break;
        case VDIV_0_01V: vdiv_value = 0.01f;  break;
        default:         vdiv_value = 1.0f;   break;
    }
    Waveform_SetVDiv(vdiv_value);
    
    Measure_SetVDiv(vdiv_value);
    
}

VDiv_Index_t VDiv_GetIndex(void)
{
    return g_vdiv_index;
}
    