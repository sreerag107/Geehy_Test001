#ifndef EVSE_CP_H
#define EVSE_CP_H

#include <stdint.h>
#include <stdbool.h>

bool EVSE_CP_Init(void);
void EVSE_CP_SetDuty(uint8_t dutyPercent);



#endif
