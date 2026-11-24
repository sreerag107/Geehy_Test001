
#include "evse_gpio.h"
#include "apm32f4xx_gpio.h"
#include "apm32f4xx_rcm.h"

void EVSE_GPIO_Init(void)
{
    GPIO_Config_T gpioConfig;

    RCM_EnableAHB1PeriphClock(RCM_AHB1_PERIPH_GPIOC);

    GPIO_ConfigStructInit(&gpioConfig);

    gpioConfig.pin   = GPIO_PIN_5;
    gpioConfig.mode  = GPIO_MODE_OUT;
    gpioConfig.otype = GPIO_OTYPE_PP;
    gpioConfig.speed = GPIO_SPEED_2MHz;
    gpioConfig.pupd  = GPIO_PUPD_NOPULL;

    GPIO_Config(GPIOC, &gpioConfig);
}



void EVSE_GPIO_TestToggle(void)
{
    GPIO_ToggleBit(GPIOC, GPIO_PIN_5);// Toggle GPIOC pin 5
    
}
