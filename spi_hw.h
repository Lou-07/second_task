#ifndef SPI_HW_H
#define SPI_HW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void SPI_Init(void);
void SPI_WriteByte(uint8_t data);
void SPI_WriteData16(uint16_t data);

#ifdef __cplusplus
}
#endif

#endif