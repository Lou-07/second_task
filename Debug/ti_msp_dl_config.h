/*
 * Copyright (c) 2023, Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ============ ti_msp_dl_config.h =============
 *  Configured MSPM0 DriverLib module declarations
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G350X
 *  by the SysConfig tool.
 */
#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G350X
#define CONFIG_MSPM0G3507

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform all required MSP DL initialization
 *
 *  This function should be called once at a point before any use of
 *  MSP DL.
 */


/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)


#define CPUCLK_FREQ                                                     32000000



/* Defines for PWM_0 */
#define PWM_0_INST                                                         TIMG6
#define PWM_0_INST_IRQHandler                                   TIMG6_IRQHandler
#define PWM_0_INST_INT_IRQN                                     (TIMG6_INT_IRQn)
#define PWM_0_INST_CLK_FREQ                                             32000000
/* GPIO defines for channel 0 */
#define GPIO_PWM_0_C0_PORT                                                 GPIOB
#define GPIO_PWM_0_C0_PIN                                          DL_GPIO_PIN_2
#define GPIO_PWM_0_C0_IOMUX                                      (IOMUX_PINCM15)
#define GPIO_PWM_0_C0_IOMUX_FUNC                     IOMUX_PINCM15_PF_TIMG6_CCP0
#define GPIO_PWM_0_C0_IDX                                    DL_TIMER_CC_0_INDEX

/* Defines for PWM_1 */
#define PWM_1_INST                                                         TIMG7
#define PWM_1_INST_IRQHandler                                   TIMG7_IRQHandler
#define PWM_1_INST_INT_IRQN                                     (TIMG7_INT_IRQn)
#define PWM_1_INST_CLK_FREQ                                             32000000
/* GPIO defines for channel 0 */
#define GPIO_PWM_1_C0_PORT                                                 GPIOA
#define GPIO_PWM_1_C0_PIN                                         DL_GPIO_PIN_28
#define GPIO_PWM_1_C0_IOMUX                                       (IOMUX_PINCM3)
#define GPIO_PWM_1_C0_IOMUX_FUNC                      IOMUX_PINCM3_PF_TIMG7_CCP0
#define GPIO_PWM_1_C0_IDX                                    DL_TIMER_CC_0_INDEX



/* Defines for TIMER_0 */
#define TIMER_0_INST                                                     (TIMA0)
#define TIMER_0_INST_IRQHandler                                 TIMA0_IRQHandler
#define TIMER_0_INST_INT_IRQN                                   (TIMA0_INT_IRQn)
#define TIMER_0_INST_LOAD_VALUE                                         (31999U)
#define TIMER_0_INST_PUB_0_CH                                                (1)
/* Defines for TIMER_1 */
#define TIMER_1_INST                                                     (TIMA1)
#define TIMER_1_INST_IRQHandler                                 TIMA1_IRQHandler
#define TIMER_1_INST_INT_IRQN                                   (TIMA1_INT_IRQn)
#define TIMER_1_INST_LOAD_VALUE                                         (31999U)
#define TIMER_1_INST_PUB_0_CH                                                (2)
/* Defines for TIMER_2 */
#define TIMER_2_INST                                                     (TIMG0)
#define TIMER_2_INST_IRQHandler                                 TIMG0_IRQHandler
#define TIMER_2_INST_INT_IRQN                                   (TIMG0_INT_IRQn)
#define TIMER_2_INST_LOAD_VALUE                                         (31999U)



/* Defines for SPI_0 */
#define SPI_0_INST                                                         SPI1
#define SPI_0_INST_IRQHandler                                   SPI1_IRQHandler
#define SPI_0_INST_INT_IRQN                                       SPI1_INT_IRQn
#define GPIO_SPI_0_PICO_PORT                                              GPIOB
#define GPIO_SPI_0_PICO_PIN                                       DL_GPIO_PIN_8
#define GPIO_SPI_0_IOMUX_PICO                                   (IOMUX_PINCM25)
#define GPIO_SPI_0_IOMUX_PICO_FUNC                   IOMUX_PINCM25_PF_SPI1_PICO
#define GPIO_SPI_0_POCI_PORT                                              GPIOB
#define GPIO_SPI_0_POCI_PIN                                       DL_GPIO_PIN_7
#define GPIO_SPI_0_IOMUX_POCI                                   (IOMUX_PINCM24)
#define GPIO_SPI_0_IOMUX_POCI_FUNC                   IOMUX_PINCM24_PF_SPI1_POCI
/* GPIO configuration for SPI_0 */
#define GPIO_SPI_0_SCLK_PORT                                              GPIOB
#define GPIO_SPI_0_SCLK_PIN                                      DL_GPIO_PIN_16
#define GPIO_SPI_0_IOMUX_SCLK                                   (IOMUX_PINCM33)
#define GPIO_SPI_0_IOMUX_SCLK_FUNC                   IOMUX_PINCM33_PF_SPI1_SCLK



/* Defines for ADC12_0 */
#define ADC12_0_INST                                                        ADC0
#define ADC12_0_INST_IRQHandler                                  ADC0_IRQHandler
#define ADC12_0_INST_INT_IRQN                                    (ADC0_INT_IRQn)
#define ADC12_0_ADCMEM_0                                      DL_ADC12_MEM_IDX_0
#define ADC12_0_ADCMEM_0_REF                     DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_0_ADCMEM_0_REF_VOLTAGE_V                                       3.3
#define ADC12_0_INST_SUB_CH                                                  (1)
#define GPIO_ADC12_0_C0_PORT                                               GPIOA
#define GPIO_ADC12_0_C0_PIN                                       DL_GPIO_PIN_27
#define GPIO_ADC12_0_IOMUX_C0                                    (IOMUX_PINCM60)
#define GPIO_ADC12_0_IOMUX_C0_FUNC                (IOMUX_PINCM60_PF_UNCONNECTED)

/* Defines for ADC12_1 */
#define ADC12_1_INST                                                        ADC1
#define ADC12_1_INST_IRQHandler                                  ADC1_IRQHandler
#define ADC12_1_INST_INT_IRQN                                    (ADC1_INT_IRQn)
#define ADC12_1_ADCMEM_0                                      DL_ADC12_MEM_IDX_0
#define ADC12_1_ADCMEM_0_REF                     DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_0_REF_VOLTAGE_V                                       3.3
#define ADC12_1_INST_SUB_CH                                                  (2)
#define GPIO_ADC12_1_C1_PORT                                               GPIOA
#define GPIO_ADC12_1_C1_PIN                                       DL_GPIO_PIN_16
#define GPIO_ADC12_1_IOMUX_C1                                    (IOMUX_PINCM38)
#define GPIO_ADC12_1_IOMUX_C1_FUNC                (IOMUX_PINCM38_PF_UNCONNECTED)



/* Defines for DMA_CH2 */
#define DMA_CH2_CHAN_ID                                                      (2)
#define ADC12_0_INST_DMA_TRIGGER                      (DMA_ADC0_EVT_GEN_BD_TRIG)
/* Defines for DMA_CH0 */
#define DMA_CH0_CHAN_ID                                                      (0)
#define ADC12_1_INST_DMA_TRIGGER                      (DMA_ADC1_EVT_GEN_BD_TRIG)
/* Defines for DMA_CH3 */
#define DMA_CH3_CHAN_ID                                                      (3)
#define SPI_0_INST_DMA_TRIGGER_0                              (DMA_SPI1_RX_TRIG)
/* Defines for DMA_CH1 */
#define DMA_CH1_CHAN_ID                                                      (1)
#define SPI_0_INST_DMA_TRIGGER_1                              (DMA_SPI1_TX_TRIG)


/* Port definition for Pin Group GPIO_SWITCH */
#define GPIO_SWITCH_PORT                                                 (GPIOA)

/* Defines for tigger: GPIOA.18 with pinCMx 40 on package pin 11 */
// pins affected by this interrupt request:["tigger"]
#define GPIO_SWITCH_INT_IRQN                                    (GPIOA_INT_IRQn)
#define GPIO_SWITCH_INT_IIDX                    (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
#define GPIO_SWITCH_tigger_IIDX                             (DL_GPIO_IIDX_DIO18)
#define GPIO_SWITCH_tigger_PIN                                  (DL_GPIO_PIN_18)
#define GPIO_SWITCH_tigger_IOMUX                                 (IOMUX_PINCM40)
/* Port definition for Pin Group ILI9341 */
#define ILI9341_PORT                                                     (GPIOB)

/* Defines for CS: GPIOB.17 with pinCMx 43 on package pin 14 */
#define ILI9341_CS_PIN                                          (DL_GPIO_PIN_17)
#define ILI9341_CS_IOMUX                                         (IOMUX_PINCM43)
/* Defines for RS: GPIOB.12 with pinCMx 29 on package pin 64 */
#define ILI9341_RS_PIN                                          (DL_GPIO_PIN_12)
#define ILI9341_RS_IOMUX                                         (IOMUX_PINCM29)
/* Defines for RST: GPIOB.15 with pinCMx 32 on package pin 3 */
#define ILI9341_RST_PIN                                         (DL_GPIO_PIN_15)
#define ILI9341_RST_IOMUX                                        (IOMUX_PINCM32)
/* Defines for LED: GPIOB.6 with pinCMx 23 on package pin 58 */
#define ILI9341_LED_PIN                                          (DL_GPIO_PIN_6)
#define ILI9341_LED_IOMUX                                        (IOMUX_PINCM23)
/* Port definition for Pin Group GPIO_Encoder */
#define GPIO_Encoder_PORT                                                (GPIOB)

/* Defines for PIN_0: GPIOB.4 with pinCMx 17 on package pin 52 */
// pins affected by this interrupt request:["PIN_0"]
#define GPIO_Encoder_INT_IRQN                                   (GPIOB_INT_IRQn)
#define GPIO_Encoder_INT_IIDX                   (DL_INTERRUPT_GROUP1_IIDX_GPIOB)
#define GPIO_Encoder_PIN_0_IIDX                              (DL_GPIO_IIDX_DIO4)
#define GPIO_Encoder_PIN_0_PIN                                   (DL_GPIO_PIN_4)
#define GPIO_Encoder_PIN_0_IOMUX                                 (IOMUX_PINCM17)
/* Defines for PIN_1: GPIOB.1 with pinCMx 13 on package pin 48 */
#define GPIO_Encoder_PIN_1_PIN                                   (DL_GPIO_PIN_1)
#define GPIO_Encoder_PIN_1_IOMUX                                 (IOMUX_PINCM13)
/* Defines for ac_dc: GPIOA.25 with pinCMx 55 on package pin 26 */
#define Output_ac_dc_PORT                                                (GPIOA)
#define Output_ac_dc_PIN                                        (DL_GPIO_PIN_25)
#define Output_ac_dc_IOMUX                                       (IOMUX_PINCM55)
/* Defines for CH_A0: GPIOB.24 with pinCMx 52 on package pin 23 */
#define Output_CH_A0_PORT                                                (GPIOB)
#define Output_CH_A0_PIN                                        (DL_GPIO_PIN_24)
#define Output_CH_A0_IOMUX                                       (IOMUX_PINCM52)
/* Defines for CH_A1: GPIOB.9 with pinCMx 26 on package pin 61 */
#define Output_CH_A1_PORT                                                (GPIOB)
#define Output_CH_A1_PIN                                         (DL_GPIO_PIN_9)
#define Output_CH_A1_IOMUX                                       (IOMUX_PINCM26)
/* Defines for REDUCE_A0: GPIOA.22 with pinCMx 47 on package pin 18 */
#define Output_REDUCE_A0_PORT                                            (GPIOA)
#define Output_REDUCE_A0_PIN                                    (DL_GPIO_PIN_22)
#define Output_REDUCE_A0_IOMUX                                   (IOMUX_PINCM47)
/* Defines for REDUCE_A1: GPIOB.18 with pinCMx 44 on package pin 15 */
#define Output_REDUCE_A1_PORT                                            (GPIOB)
#define Output_REDUCE_A1_PIN                                    (DL_GPIO_PIN_18)
#define Output_REDUCE_A1_IOMUX                                   (IOMUX_PINCM44)
/* Defines for OPA_A0: GPIOA.24 with pinCMx 54 on package pin 25 */
#define Output_OPA_A0_PORT                                               (GPIOA)
#define Output_OPA_A0_PIN                                       (DL_GPIO_PIN_24)
#define Output_OPA_A0_IOMUX                                      (IOMUX_PINCM54)
/* Defines for OPA_A1: GPIOA.17 with pinCMx 39 on package pin 10 */
#define Output_OPA_A1_PORT                                               (GPIOA)
#define Output_OPA_A1_PIN                                       (DL_GPIO_PIN_17)
#define Output_OPA_A1_IOMUX                                      (IOMUX_PINCM39)
/* Defines for ac_dc2: GPIOB.3 with pinCMx 16 on package pin 51 */
#define Output_ac_dc2_PORT                                               (GPIOB)
#define Output_ac_dc2_PIN                                        (DL_GPIO_PIN_3)
#define Output_ac_dc2_IOMUX                                      (IOMUX_PINCM16)
/* Defines for CH2_A0: GPIOA.8 with pinCMx 19 on package pin 54 */
#define Output_CH2_A0_PORT                                               (GPIOA)
#define Output_CH2_A0_PIN                                        (DL_GPIO_PIN_8)
#define Output_CH2_A0_IOMUX                                      (IOMUX_PINCM19)
/* Defines for CH2_A1: GPIOB.19 with pinCMx 45 on package pin 16 */
#define Output_CH2_A1_PORT                                               (GPIOB)
#define Output_CH2_A1_PIN                                       (DL_GPIO_PIN_19)
#define Output_CH2_A1_IOMUX                                      (IOMUX_PINCM45)
/* Defines for REDUCE2_A0: GPIOB.20 with pinCMx 48 on package pin 19 */
#define Output_REDUCE2_A0_PORT                                           (GPIOB)
#define Output_REDUCE2_A0_PIN                                   (DL_GPIO_PIN_20)
#define Output_REDUCE2_A0_IOMUX                                  (IOMUX_PINCM48)
/* Defines for REDUCE2_A1: GPIOB.13 with pinCMx 30 on package pin 1 */
#define Output_REDUCE2_A1_PORT                                           (GPIOB)
#define Output_REDUCE2_A1_PIN                                   (DL_GPIO_PIN_13)
#define Output_REDUCE2_A1_IOMUX                                  (IOMUX_PINCM30)
/* Defines for OPA2_A0: GPIOA.10 with pinCMx 21 on package pin 56 */
#define Output_OPA2_A0_PORT                                              (GPIOA)
#define Output_OPA2_A0_PIN                                      (DL_GPIO_PIN_10)
#define Output_OPA2_A0_IOMUX                                     (IOMUX_PINCM21)
/* Defines for OPA2_A1: GPIOA.31 with pinCMx 6 on package pin 39 */
#define Output_OPA2_A1_PORT                                              (GPIOA)
#define Output_OPA2_A1_PIN                                      (DL_GPIO_PIN_31)
#define Output_OPA2_A1_IOMUX                                      (IOMUX_PINCM6)
/* Defines for UP: GPIOA.12 with pinCMx 34 on package pin 5 */
#define GPIO_MENU_UP_PORT                                                (GPIOA)
#define GPIO_MENU_UP_PIN                                        (DL_GPIO_PIN_12)
#define GPIO_MENU_UP_IOMUX                                       (IOMUX_PINCM34)
/* Defines for DOWN: GPIOA.13 with pinCMx 35 on package pin 6 */
#define GPIO_MENU_DOWN_PORT                                              (GPIOA)
#define GPIO_MENU_DOWN_PIN                                      (DL_GPIO_PIN_13)
#define GPIO_MENU_DOWN_IOMUX                                     (IOMUX_PINCM35)
/* Defines for OK: GPIOB.0 with pinCMx 12 on package pin 47 */
#define GPIO_MENU_OK_PORT                                                (GPIOB)
#define GPIO_MENU_OK_PIN                                         (DL_GPIO_PIN_0)
#define GPIO_MENU_OK_IOMUX                                       (IOMUX_PINCM12)



/* Defines for DAC12 */
#define DAC12_IRQHandler                                         DAC0_IRQHandler
#define DAC12_INT_IRQN                                           (DAC0_INT_IRQn)
#define GPIO_DAC12_OUT_PORT                                                GPIOA
#define GPIO_DAC12_OUT_PIN                                        DL_GPIO_PIN_15
#define GPIO_DAC12_IOMUX_OUT                                     (IOMUX_PINCM37)
#define GPIO_DAC12_IOMUX_OUT_FUNC                   IOMUX_PINCM37_PF_UNCONNECTED


/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
void SYSCFG_DL_PWM_0_init(void);
void SYSCFG_DL_PWM_1_init(void);
void SYSCFG_DL_TIMER_0_init(void);
void SYSCFG_DL_TIMER_1_init(void);
void SYSCFG_DL_TIMER_2_init(void);
void SYSCFG_DL_SPI_0_init(void);
void SYSCFG_DL_ADC12_0_init(void);
void SYSCFG_DL_ADC12_1_init(void);
void SYSCFG_DL_DMA_init(void);

void SYSCFG_DL_DAC12_init(void);

bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
