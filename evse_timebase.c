#include "evse_timebase.h"


#include "apm32f405xx.h"


static volatile uint32_t millis = 0;

bool Evse_Time_Init(void)
{
    SystemCoreClockUpdate();//update system core clock

    if(SystemCoreClock < 1000U){ //check if system core clock is less than 1 kHz

        return false;
    }
    millis = 0;

    if(SysTick_Config(SystemCoreClock / 1000U) != 0U){
        return false;
    }

    return true;//Interrupt Generated for 1 millisecond tick
}

void SysTick_Handler(void)
{
    millis++;
}

uint32_t Evse_Time_Millis(void)
{
    return millis;
}   