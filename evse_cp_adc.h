#ifndef EVSE_CP_ADC_H
#define EVSE_CP_ADC_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
CP_STATE_UNKNOWN=0,
CP_STATE_A,
CP_STATE_B,
CP_STATE_C,
CP_STATE_D,
CP_STATE_E,
CP_STATE_F
} CP_State_t;



void EVSE_CP_ADC_Init(void);

bool EVSE_CP_ADC_Read(uint16_t *value);

float EVSE_CP_ADC_ToVoltage(uint16_t value);

float EVSE_ADC_V_CPVoltage(float adcVoltage);

CP_State_t EVSE_CP_GetState(uint16_t value);

bool EVSE_CP_ADC_GetLatestRaw(uint16_t *value);








#endif // EVSE_CP_ADC_H