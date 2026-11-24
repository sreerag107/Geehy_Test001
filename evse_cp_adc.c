#include "evse_cp_adc.h"
#include "apm32f4xx_adc.h"
#include "apm32f4xx_gpio.h"
#include "apm32f4xx_rcm.h"
#include "apm32f4xx_misc.h"


static volatile uint16_t cpAdcLatestRaw = 0;
static volatile uint32_t cpAdcSampleCount = 0;
static volatile uint32_t cpAdcOverrunCount = 0;
static volatile bool cpAdcValid = false;


void EVSE_CP_ADC_Init(void)
{
    GPIO_Config_T gpioConfig;
    ADC_Config_T adcConfig;
    ADC_CommonConfig_T adcCommonConfig; // Common ADC configuration structure


    // Enable the ADC and GPIO clocks
    RCM_EnableAHB1PeriphClock(RCM_AHB1_PERIPH_GPIOA);
    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_ADC1);
    // Configure GPIO PA0 for ADC input
    GPIO_ConfigStructInit(&gpioConfig); // Initialize GPIO configuration structure with default values
    gpioConfig.mode = GPIO_MODE_AN;
    gpioConfig.pin = GPIO_PIN_0;
    gpioConfig.pupd = GPIO_PUPD_NOPULL;
    GPIO_Config(GPIOA, &gpioConfig);

    //Reset and configure the ADC

    ADC_Reset(); // Reset ADC1 to default state
    ADC_CommonConfigStructInit(&adcCommonConfig); // Initialize common ADC configuration structure with default values
    adcCommonConfig.mode = ADC_MODE_INDEPENDENT;
    adcCommonConfig.prescaler = ADC_PRESCALER_DIV8;
    adcCommonConfig.accessMode = ADC_ACCESS_MODE_DISABLED;
    adcCommonConfig.twoSampling = ADC_TWO_SAMPLING_5CYCLES; // Set the two sampling delay

    ADC_CommonConfig(&adcCommonConfig); // Apply the common ADC configuration



    ADC_ConfigStructInit(&adcConfig); // Initialize ADC configuration structure with default values

    adcConfig.resolution = ADC_RESOLUTION_12BIT; // Set ADC resolution to 12 bits
    adcConfig.dataAlign = ADC_DATA_ALIGN_RIGHT; // Set data alignment to right
    adcConfig.scanConvMode = DISABLE; // Disable scan conversion mode
    adcConfig.continuousConvMode = DISABLE; // Disable continuous conversion mode
    adcConfig.extTrigEdge=ADC_EXT_TRIG_EDGE_RISING; // 
    adcConfig.extTrigConv = ADC_EXT_TRIG_CONV_TMR1_CC2; // Set the external trigger source to Timer 1 Channel 2
    adcConfig.nbrOfChannel=1;
    ADC_Config(ADC1, &adcConfig); // Apply the ADC configuration

    ADC_ConfigRegularChannel(ADC1, ADC_CHANNEL_0, 1,ADC_SAMPLETIME_84CYCLES); // Configure ADC channel 0 as the first regular channel with a sample time of 84 cycles
    ADC_ClearStatusFlag(ADC1, ADC_FLAG_EOC|ADC_FLAG_OVR); // Clear the end of conversion and overrun flags
    ADC_EnableInterrupt(ADC1, ADC_INT_EOC|ADC_INT_OVR); // Enable the end of conversion interrupt for ADC1
    NVIC_EnableIRQRequest(ADC_IRQn,1,1); // Enable the ADC interrupt in the NVIC with priority 1 and subpriority 1
   
    // Enable the ADC
    ADC_Enable(ADC1);
		//ADC_SoftwareStartConv(ADC1);

}


/*bool EVSE_CP_ADC_Read(uint16_t* value){
    if(value == 0){
        return false;
    }
    
    

    ADC_ClearStatusFlag(ADC1, ADC_FLAG_EOC); // Clear the end of conversion flag

    ADC_SoftwareStartConv(ADC1); // Start the ADC conversion

    uint32_t timeout = 1000000; // Timeout value to prevent infinite loop

    while(ADC_ReadStatusFlag(ADC1, ADC_FLAG_EOC) == RESET)
    {
        if(--timeout == 0)
        {
            return false; // Timeout occurred
        }
    }

    *value = ADC_ReadConversionValue(ADC1); // Read the ADC conversion result
    return true; // Conversion successful


}*/
float EVSE_CP_ADC_ToVoltage(uint16_t value){
    const float referenceVoltage = 3.3f; // Reference voltage for the ADC
    return ((float)value * referenceVoltage ) / 4095.0f; // Convert ADC value to voltage based on 12-bit resolution
}


float EVSE_ADC_V_CPVoltage(float adcVoltage){
    const float offset = 1.86714f;
    const float gain = 0.11735f;

    return (adcVoltage - offset) / gain;
}


CP_State_t EVSE_CP_GetState(uint16_t value){
    if(value>=3700U && value<=4095U){
        return CP_STATE_A;
    }
    if(value>=3200U && value<3699U){
        return CP_STATE_B;
    }
    if(value>=2700U && value<3100U){
        return CP_STATE_C;
    }
    if(value>=2000U && value<2699U){
        return CP_STATE_D;
    }
    if(value>=1000U && value<1999U){
        return CP_STATE_E;
    }

    return CP_STATE_UNKNOWN;



}


void ADC_IRQHandler(void)
{
    // Check for ADC overrun first
    if (ADC_ReadStatusFlag(ADC1, ADC_FLAG_OVR) == SET)
    {
        cpAdcOverrunCount++;
        cpAdcValid = false;

        // Discard potentially invalid data
        (void)ADC_ReadConversionValue(ADC1);

        // Clear pending flags
        ADC_ClearStatusFlag(
            ADC1,
            ADC_FLAG_OVR | ADC_FLAG_EOC
        );

        return;
    }

    // 2. Check end-of-conversion interrupt
    if (ADC_ReadIntFlag(ADC1, ADC_INT_FLAG_EOC) == SET)
    {
        // Read the conversion result
        uint16_t raw = ADC_ReadConversionValue(ADC1);

        // Store the measurement
        cpAdcLatestRaw = raw;

        // Increment successful sample count
        cpAdcSampleCount++;

        // Mark that a result has been received
        cpAdcValid = true;

        // Clear the EOC status flag
        ADC_ClearStatusFlag(ADC1, ADC_FLAG_EOC);
    }
}

bool EVSE_CP_ADC_GetLatestRaw(uint16_t *value){
    static uint32_t lastReadCount = 0;
    if(value==0){

        return false;
    }
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
     uint32_t currentReadCount = cpAdcSampleCount;


     bool newSample = cpAdcValid && (currentReadCount != lastReadCount);
     if(newSample){
         *value = cpAdcLatestRaw;
         lastReadCount = currentReadCount;
     }





    __set_PRIMASK(primask);
    return newSample;   
}

