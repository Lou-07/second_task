#include "spi_hw.h"
#include "ti_msp_dl_config.h" 

#define LCD_SPI_INST    SPI_0_INST


void SPI_Init(void)
{
    // 空函数，仅作为占位符，保持接口统一
}


void SPI_WriteByte(uint8_t data)
{


    // 1. 等待发送 FIFO 有空位
    while (DL_SPI_isTXFIFOFull(LCD_SPI_INST));
    
    // 将数据写入发送寄存器
    DL_SPI_transmitData8(LCD_SPI_INST, data);
    
    // 等待总线空闲（确保 CS 拉高前传输已完成）
    while (DL_SPI_isBusy(LCD_SPI_INST));

 }


void SPI_WriteData16(uint16_t data)
{
    SPI_WriteByte((uint8_t)(data >> 8));
    SPI_WriteByte((uint8_t)(data & 0xFF));
}// 发送 16 位数据（先高字节后低字节）