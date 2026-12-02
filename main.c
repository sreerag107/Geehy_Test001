#include "apm32f405xx.h"
#include "evse_gpio.h"
#include "evse_cp.h"
#include "evse_cp_adc.h"
#include "evse_timebase.h"
#include "e_meter_spi.h"
#include "atm90e26.h"
#include <stdint.h>	
#include <stdbool.h>
#define CP_ADC_TIMEOUT_MS 20U

volatile uint16_t g_adcValue = 0;
volatile uint32_t g_adcSampleCount = 0;
volatile CP_State_t g_cpState = CP_STATE_UNKNOWN;
volatile bool g_cpAdcTimedout = true;

 uint16_t g_ugain = 0;

volatile uint16_t g_debugAdjStart = 0;
volatile uint16_t g_debugUoffset = 0;
volatile uint16_t g_debugMMode = 0;
volatile uint16_t g_debugSysStatus = 0;


//

/*volatile bool g_meterWriteOk = false;
volatile bool g_meterReadOk = false;
volatile uint16_t g_meterReadback = 0;*/

ATM90E26_t g_meter = {0};
volatile bool g_meterInitOK = false;
volatile bool g_meterVoltageReadOK = false;
volatile bool g_meterReadOk = false;



int main (void){

	if(!Evse_Time_Init()){
		while(1){
			//time base init failed
		}
	}

	
	EVSE_GPIO_Init();//testing
	E_Meter_SPI_Init();
	g_meterInitOK = ATM90E26_Begin(&g_meter);
	if (g_meterInitOK)
	{
    
	}


	


	//
	/*uint16_t read_back = 0;
	g_meterWriteOk=E_Meter_SPI_WriteRegister(0x02, 0x0030U);

		if(g_meterWriteOk){
			g_meterReadOk = E_Meter_SPI_ReadRegister(0x06, &read_back);
			if(g_meterReadOk){
				g_meterReadback = read_back;
			}
		}

	*/
	//
	EVSE_CP_ADC_Init();
	

	if (!EVSE_CP_Init()){

		while(1){


			//timer clk config failed
		}
	}

	EVSE_CP_SetDuty(50);
	uint16_t adcValue = 0;
	uint32_t lastAdcTime = Evse_Time_Millis();
	uint32_t lastBlinkTime = Evse_Time_Millis();
	uint32_t lastMeterReadTime = Evse_Time_Millis();

	
	while(1){
		uint32_t currentTime = Evse_Time_Millis();
			    // Toggle LED every 500 milliseconds
    if ((uint32_t)(currentTime - lastBlinkTime) >= 500U)
    {
        lastBlinkTime = currentTime;
        EVSE_GPIO_TestToggle();
			
    }

		if (EVSE_CP_ADC_GetLatestRaw(&adcValue)){
			g_adcValue = adcValue;
			g_adcSampleCount++;
			lastAdcTime = currentTime;
			g_cpAdcTimedout = false;
			g_cpState = EVSE_CP_GetState(adcValue);

		}
		if ((uint32_t)(currentTime - lastAdcTime) >= CP_ADC_TIMEOUT_MS){
			g_cpAdcTimedout = true;
			g_cpState = CP_STATE_UNKNOWN;
		}


		if ((uint32_t)(currentTime - lastMeterReadTime) >= 1000U)
		{
			lastMeterReadTime = currentTime;
			if (g_meterInitOK)
			{
				g_meter.consecutiveMeasurementFailure = 0;
				g_meterReadOk = ATM90E26_ReadMeasurement(&g_meter);
				E_Meter_SPI_ReadRegister(0x31, &g_ugain); // Handle read error if necessary
				E_Meter_SPI_ReadRegister(0x30, (uint16_t *)&g_debugAdjStart);
    			E_Meter_SPI_ReadRegister(0x34, (uint16_t *)&g_debugUoffset);
    			E_Meter_SPI_ReadRegister(0x2B, (uint16_t *)&g_debugMMode);
    			E_Meter_SPI_ReadRegister(0x01, (uint16_t *)&g_debugSysStatus);
			}
			if (g_meterReadOk)
			{
				g_meter.consecutiveMeasurementFailure = 0;
			}
			else
			{
				if (g_meter.consecutiveMeasurementFailure < UINT32_MAX)
				{
					g_meter.consecutiveMeasurementFailure++;
				}
			}

		}
	}




}



