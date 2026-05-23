#include "relay_ac_dc.h"
#include "ti_msp_dl_config.h" 


 volatile Coupling_Mode_t current_mode = COUPLING_AC;

void Relay_Init(void)
{
    DL_GPIO_clearPins(Output_ac_dc_PORT, Output_ac_dc_PIN); // 默认ac
    DL_GPIO_clearPins(Output_ac_dc2_PORT, Output_ac_dc2_PIN);
    current_mode = COUPLING_AC;
}


static void Relay_SetCoupling(Coupling_Mode_t mode)
  {
     if (mode == COUPLING_DC) {
       DL_GPIO_setPins(Output_ac_dc_PORT, Output_ac_dc_PIN);   // 吸合，DC耦合
       DL_GPIO_setPins(Output_ac_dc2_PORT, Output_ac_dc2_PIN); 
  } else {
      DL_GPIO_clearPins(Output_ac_dc_PORT, Output_ac_dc_PIN); // 释放，AC耦合
      DL_GPIO_clearPins(Output_ac_dc2_PORT, Output_ac_dc2_PIN);
     }
     current_mode = mode;
 }

void Relay_ToggleCoupling(void)
{
    if (current_mode == COUPLING_DC) {
        Relay_SetCoupling(COUPLING_AC);
    } else {
        Relay_SetCoupling(COUPLING_DC);
    }
}