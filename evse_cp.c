#include "evse_cp.h"

#include "apm32f4xx_gpio.h"
#include "apm32f4xx_rcm.h"
#include "apm32f4xx_tmr.h"


#define CP_PWM_PERIOD 1000U // PWM period in microseconds
#define CP_COUNTER_CLOCK 1000000U // Counter clock frequency in Hz (1 MHz)


bool EVSE_CP_Init(void)
{
    GPIO_Config_T gpioConfig; // GPIO configuration structure
    TMR_BaseConfig_T tmrBaseConfig; // Timer base configuration structure
    TMR_OCConfig_T pwmConfig; // Timer output compare configuration structure
    TMR_OCConfig_T adcTriggerConfig; // Timer output compare configuration structure for ADC trigger

    uint32_t pclk1 = 0;
    uint32_t pclk2 = 0;
    uint32_t timerClock = 0; // Variable to hold the timer clock frequency
    uint32_t prescaler = 0; // Variable to hold the calculated prescaler value

    RCM_ReadPCLKFreq(&pclk1, &pclk2); // Read the peripheral clock frequencies
    (void)pclk1; // Suppress unused variable warning for pclk1

    timerClock=(pclk2==RCM_ReadHCLKFreq())?pclk2:(2U * pclk2); // Calculate the timer clock frequency based on PCLK2

    if((timerClock<CP_COUNTER_CLOCK)||(timerClock % CP_COUNTER_CLOCK != 0U)){

        return false; // Return false if the timer clock is less than the desired counter clock or not a multiple of it
    }

    prescaler = (timerClock / CP_COUNTER_CLOCK); // Calculate the prescaler value

    if(prescaler==0U||prescaler > 65536U){

        return false; // Return false if the prescaler value exceeds the maximum allowed value
    }


    //Enable GPIO and TIM1 clocks
    RCM_EnableAHB1PeriphClock(RCM_AHB1_PERIPH_GPIOA);
    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_TMR1);


    //COnfigure PA8 as Tim1_CH1

    GPIO_ConfigStructInit(&gpioConfig); // Initialize the GPIO configuration structure with default values
    gpioConfig.pin = GPIO_PIN_8; // Set the pin to be configured (PA8)
    gpioConfig.mode = GPIO_MODE_AF; // Set the mode to alternate function
    gpioConfig.speed = GPIO_SPEED_2MHz; // Set the speed to high
    gpioConfig.otype = GPIO_OTYPE_PP; // Set the output type to push-pull
    gpioConfig.pupd = GPIO_PUPD_NOPULL; // Set no pull-up or pull

    GPIO_Config(GPIOA, &gpioConfig); // Configure the GPIOA pin with the specified settings`
    GPIO_ConfigPinAF(GPIOA, GPIO_PIN_SOURCE_8, GPIO_AF_TMR1); // Set the alternate function for PA8 to TMR1

    //Configure timer frequency
    TMR_ConfigTimeBaseStructInit(&tmrBaseConfig);  // Initialize the timer base configuration structure with default values
    tmrBaseConfig.countMode = TMR_COUNTER_MODE_UP; // Set the timer to count up
    tmrBaseConfig.clockDivision = TMR_CLOCK_DIV_1;// Set the clock division to 1 (no division)
    tmrBaseConfig.division = (uint16_t)(prescaler - 1U);// Set the division (prescaler) value for the timer
    tmrBaseConfig.period = CP_PWM_PERIOD - 1U;// Set the auto-reload value for the timer (PWM period)
    tmrBaseConfig.repetitionCounter = 0U;// Set the repetition counter for the timer (no repetition)

    TMR_ConfigTimeBase(TMR1, &tmrBaseConfig);

    //Confugure PWM CHANNEL 1

    TMR_ConfigOCStructInit(&pwmConfig);

    pwmConfig.mode = TMR_OC_MODE_PWM1;// Set the output compare mode to PWM1
    pwmConfig.outputState = TMR_OC_STATE_ENABLE;// Enable the output state for the PWM channel
    pwmConfig.outputNState = TMR_OC_NSTATE_DISABLE;// Disable the complementary output state for the PWM channel
    pwmConfig.polarity = TMR_OC_POLARITY_HIGH;// Set the output polarity to high
    pwmConfig.pulse = 500U;// Set the initial pulse width for the PWM channel

    TMR_ConfigOC1(TMR1, &pwmConfig);

    TMR_ConfigOC1Preload(TMR1, TMR_OC_PRELOAD_ENABLE);// Enable the preload for the PWM channel 1
    TMR_EnableAutoReload(TMR1);// Enable the auto-reload for the timer


    
    // Configure the timer to trigger ADC conversion on update event
    TMR_ConfigOCStructInit(&adcTriggerConfig);
    adcTriggerConfig.mode = TMR_OC_MODE_PWM2; // Set the mode to timer input capture
    adcTriggerConfig.outputState = TMR_OC_STATE_ENABLE; // Disable the output state for the ADC trigger
    adcTriggerConfig.outputNState = TMR_OC_NSTATE_DISABLE; // Disable the complementary output state for the ADC trigger

    adcTriggerConfig.pulse = 250U;


    TMR_ConfigOC2(TMR1, &adcTriggerConfig); // Apply the ADC trigger configuration to channel 2

    




    //Start PWM

    TMR_EnablePWMOutputs(TMR1);// Enable the PWM outputs for the timer
    TMR_Enable(TMR1);// Start the timer

    return true;
}

void EVSE_CP_SetDuty(uint8_t dutyPercent){
if (dutyPercent > 100U){

    dutyPercent = 100U;
}

uint32_t pulse = (CP_PWM_PERIOD * dutyPercent) / 100U;

TMR_ConfigCompare1(TMR1, pulse);// Configure the compare value for channel 1 (set the duty cycle)
}


