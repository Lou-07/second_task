#ifndef VDIV_H
#define VDIV_H

#include <stdint.h>


typedef enum {
    VDIV_1V = 0,  
    VDIV_0_1V,
    VDIV_0_01V,          
    VDIV_COUNT
} VDiv_Index_t;


void VDiv_Init(void);


void VDiv_Down(void);


void VDiv_Up(void);


void VDiv_Set(VDiv_Index_t index);


VDiv_Index_t VDiv_GetIndex(void);//auto_setv调用



#endif