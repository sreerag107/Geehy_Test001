#ifndef E_METER_SPI_H

#define E_METER_SPI_H

#include <stdint.h>
#include <stdbool.h>


void E_Meter_SPI_Init(void);
bool E_Meter_SPI_TransferByte(uint8_t txData, uint8_t* rxData);
bool E_Meter_SPI_ReadRegister(uint8_t address, uint16_t* value);
bool E_Meter_SPI_WriteRegister(uint8_t address, uint16_t value);



#endif // E_METER_SPI_H