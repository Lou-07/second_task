#include "menu.h"
#include "switch.h"
#include "ili9341_driver.h"
#include "reveal_wave.h"
#include "speed_control.h"
#include "vdiv.h"
#include "auto.h"
#include "calibration.h"
#include "tigger.h"
#include "fft.h"
#include "relay_ac_dc.h"
#include <stdio.h>
#include <stdbool.h>




typedef enum {
    MENU_ITEM_SINGLE_TRIGGER = 0,
    MENU_ITEM_CONT_TRIGGER,

    MENU_ITEM_AUTO_TRIGGER_V,
    MENU_ITEM_AUTO_VDIV,
    MENU_ITEM_AUTO_SPEED,
    MENU_ITEM_AUTO_ALL,

    MENU_ITEM_VDIV_UP,
    MENU_ITEM_VDIV_DOWN,

    MENU_ITEM_CH_MODE,
    MENU_ITEM_AC_DC,

    MENU_ITEM_FFT,
    MENU_ITEM_CALIB,

    MENU_ITEM_EXIT,

    MENU_ITEM_COUNT
} Menu_Item_t;



volatile static bool g_menu_open = false;
volatile static int g_menu_index = 0;
volatile static int g_menu_top = 0;



#define MENU_X              6
#define MENU_Y              28//上部20像素，不遮挡
#define MENU_W              (SCREEN_WIDTH - 12)
#define MENU_HE              (SCREEN_HEIGHT - 56)
#define MENU_LINE_H         18//字符函数16，避免挤到一起

#define MENU_TITLE_Y        (MENU_Y + 6)
#define MENU_FIRST_LINE_Y   (MENU_Y + 28)//6+16=22


#define MENU_VISIBLE_LINES  12



static void Menu_AdjustTop(void)
{
    if (g_menu_index < g_menu_top) {
        g_menu_top = g_menu_index;
    }

    if (g_menu_index >= g_menu_top + MENU_VISIBLE_LINES) {
        g_menu_top = g_menu_index - MENU_VISIBLE_LINES + 1;
    }

    if (g_menu_index == 0) {
        g_menu_top = 0;
    }

    if (g_menu_top < 0) {
        g_menu_top = 0;
    }
}

static const char *Menu_GetItemName(Menu_Item_t item)
{
    switch (item) {
        case MENU_ITEM_SINGLE_TRIGGER:
            return "Single";

        case MENU_ITEM_CONT_TRIGGER:
            return "Continuous";

        case MENU_ITEM_AUTO_TRIGGER_V:
            return "Auto Trigger";

        case MENU_ITEM_AUTO_VDIV:
            return "Auto V/div";

        case MENU_ITEM_AUTO_SPEED:
            return "Auto Speed";

        case MENU_ITEM_AUTO_ALL:
            return "Auto All";

        case MENU_ITEM_VDIV_UP:
            return "V/div Up";

        case MENU_ITEM_VDIV_DOWN:
            return "V/div Down";

        case MENU_ITEM_CH_MODE:
            return "CH Mode";

        case MENU_ITEM_AC_DC:
            return "AC/DC";

        case MENU_ITEM_FFT:
            return "FFT";

        case MENU_ITEM_CALIB:
            return "Calibration";

        case MENU_ITEM_EXIT:
            return "Exit";

        default:
            return "";
    }
}

static void Menu_DrawLine(int visible_line, int item_index)
{
    int y = MENU_FIRST_LINE_Y + visible_line * MENU_LINE_H;

    bool selected = (item_index == g_menu_index);

    if (selected) {
        ILI9341_fill(MENU_X + 2,y - 1,MENU_X + MENU_W - 4,y + 15,DARKBLUE);

        ILI9341_draw_string(MENU_X + 8,y,Menu_GetItemName((Menu_Item_t)item_index),YELLOW);
    } else {
        ILI9341_fill(MENU_X + 2, y - 1, MENU_X + MENU_W - 4, y + 15, BLACK);

        ILI9341_draw_string(MENU_X + 8, y, Menu_GetItemName((Menu_Item_t)item_index),WHITE);
    }
}

static void Menu_Draw(void)
{

    ILI9341_draw_rectangle(MENU_X, MENU_Y, MENU_X + MENU_W, MENU_Y + MENU_HE, CYAN);

    ILI9341_draw_string(MENU_X + 8,MENU_TITLE_Y, "MENU", GREEN);


    for (int i = 0; i < MENU_VISIBLE_LINES; i++) {
        int item_index = g_menu_top + i;

        if (item_index >= MENU_ITEM_COUNT) {
            break;
        }

        Menu_DrawLine(i, item_index);
    }
}



static void Menu_ExecuteCurrent(void)
{
    switch ((Menu_Item_t)g_menu_index) {

        case MENU_ITEM_SINGLE_TRIGGER:

            Trigger_SetMode(TRIG_MODE_SINGLE);
            Trigger_Arm();
            Menu_Close();
            break;

        case MENU_ITEM_CONT_TRIGGER:
        
            Trigger_SetMode(TRIG_MODE_NORMAL);
            Trigger_Arm();
            Menu_Close();
            break;

        case MENU_ITEM_AUTO_TRIGGER_V:
          
            Menu_Close();
            Auto_SetTrig();
            break;

        case MENU_ITEM_AUTO_VDIV:
           
            Menu_Close();
            Auto_SetVDiv();
            break;

        case MENU_ITEM_AUTO_SPEED:
           
            Menu_Close();

            Auto_SetSpeed();

            FFT_ResetAverage();


            break;

        case MENU_ITEM_AUTO_ALL:
           
            Menu_Close();

            Auto_SetAll();

            FFT_ResetAverage();

            break;

        case MENU_ITEM_VDIV_UP:
           
            VDiv_Up();

            UI_UpdateTopBar(FFT_IsMode() ? "FFT" : SpeedControl_GetString(),Waveform_GetVDiv(),0.0f);
            break;

        case MENU_ITEM_VDIV_DOWN:
           
            VDiv_Down();

            UI_UpdateTopBar(FFT_IsMode() ? "FFT" : SpeedControl_GetString(),Waveform_GetVDiv(),0.0f);
            break;

        case MENU_ITEM_CH_MODE:
          
            Toggle_Channel_Display();
            UI_ClearWaveformArea();
            Menu_Close();
            break;

        case MENU_ITEM_AC_DC:
          
            Relay_ToggleCoupling();
            break;

        case MENU_ITEM_FFT:
           
            Menu_Close();
            FFT_ToggleMode();
            break;

        case MENU_ITEM_CALIB:
    
            Menu_Close();
            DL_TimerG_startCounter(PWM_0_INST);
            DL_TimerG_startCounter(PWM_1_INST);


        DL_GPIO_setPins(Output_CH_A0_PORT, Output_CH_A0_PIN);
        DL_GPIO_setPins(Output_CH_A1_PORT, Output_CH_A1_PIN);
        DL_GPIO_setPins(Output_CH2_A0_PORT, Output_CH2_A0_PIN);
        DL_GPIO_setPins(Output_CH2_A1_PORT, Output_CH2_A1_PIN);
            for (volatile int i = 0; i < 100000; i++);
            
            Calib_Perform();
            DL_TimerG_stopCounter(PWM_0_INST);
            DL_TimerG_stopCounter(PWM_1_INST);
            Mux_SetMode(MUX_MODE_EXT);
            break;

        case MENU_ITEM_EXIT:
            Menu_Close();
            break;

        default:
            break;
    }
}



void Menu_Init(void)
{
    g_menu_open = false;
    g_menu_index = 0;
    g_menu_top = 0;
}

void Menu_Open(void)
{
    g_menu_open = true;
    g_menu_index = 0;
    g_menu_top = 0;

    Menu_Draw();
}

void Menu_Close(void)
{
    g_menu_open = false;

    UI_ClearWaveformArea();

    if (FFT_IsMode()) {
        UI_UpdateTopBar("FFT", Waveform_GetVDiv(), 0.0f);
    } else {
        UI_UpdateTopBar(SpeedControl_GetString(), Waveform_GetVDiv(), 0.0f);
    }
}

bool Menu_IsOpen(void)
{
    return g_menu_open;
}

void Menu_Update(Menu_Key_t key)
{
    if (!g_menu_open) {
        if (key == MENU_KEY_OK) {
            Menu_Open();
        }

        return;
    }

    switch (key) {
        case MENU_KEY_UP:
            g_menu_index--;

            if (g_menu_index < 0) {
                g_menu_index = MENU_ITEM_COUNT - 1;
            }

            Menu_AdjustTop();
            Menu_Draw();
            break;

        case MENU_KEY_DOWN:
            g_menu_index++;

            if (g_menu_index >= MENU_ITEM_COUNT) {
                g_menu_index = 0;
            }

            Menu_AdjustTop();
            Menu_Draw();
            break;

        case MENU_KEY_OK:
            Menu_ExecuteCurrent();

            if (g_menu_open) {
                Menu_Draw();
            }
            break;

        default:
            break;
    }
}


Menu_Key_t ConvertKeyToMenuKey(KeyID_t key)
{
    switch (key) {
        case KEY_MENU_UP:
            return MENU_KEY_UP;

        case KEY_MENU_DOWN:
            return MENU_KEY_DOWN;

        case KEY_MENU_OK:
            return MENU_KEY_OK;

        default:
            return MENU_KEY_NONE;
    }
}