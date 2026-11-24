#include "e_meter_spi.h"
#include "apm32f4xx.h"
#include "apm32f4xx_spi.h"
#include "apm32f4xx_rcm.h"
#include "apm32f4xx_gpio.h"

void E_Meter_SPI_Init(void)
{
    GPIO_Config_T gpioConfig;
    SPI_Config_T spiConfig;

    RCM_EnableAHB1PeriphClock(RCM_AHB1_PERIPH_GPIOB);//Enable GPIOB clock
    RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_SPI2);//Enable SPI2 clock


    GPIO_WriteBitValue(GPIOB, GPIO_PIN_12, BIT_SET); // make device not selected

    GPIO_ConfigStructInit(&gpioConfig);

    gpioConfig.pin = GPIO_PIN_12;
    gpioConfig.mode = GPIO_MODE_OUT;
    gpioConfig.speed = GPIO_SPEED_2MHz;
    gpioConfig.otype = GPIO_OTYPE_PP;
    gpioConfig.pupd = GPIO_PUPD_NOPULL;
    GPIO_Config(GPIOB, &gpioConfig);

    // Configure SPI2 pins (PB13-SCK, PB14-MISO, PB15-MOSI)
    GPIO_ConfigStructInit(&gpioConfig);
    gpioConfig.pin = GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    gpioConfig.mode = GPIO_MODE_AF;
    gpioConfig.speed = GPIO_SPEED_100MHz;
    gpioConfig.otype = GPIO_OTYPE_PP;
    gpioConfig.pupd = GPIO_PUPD_NOPULL;
    GPIO_Config(GPIOB, &gpioConfig);

    GPIO_ConfigPinAF(GPIOB, GPIO_PIN_SOURCE_13, GPIO_AF_SPI2);
    GPIO_ConfigPinAF(GPIOB, GPIO_PIN_SOURCE_14, GPIO_AF_SPI2);
    GPIO_ConfigPinAF(GPIOB, GPIO_PIN_SOURCE_15, GPIO_AF_SPI2);

    SPI_ConfigStructInit(&spiConfig);

    spiConfig.mode = SPI_MODE_MASTER;
    spiConfig.direction = SPI_DIRECTION_2LINES_FULLDUPLEX;
    spiConfig.length = SPI_DATA_LENGTH_8B;
    spiConfig.polarity = SPI_CLKPOL_HIGH;
    spiConfig.phase = SPI_CLKPHA_2EDGE;
    spiConfig.nss = SPI_NSS_SOFT;
    spiConfig.baudrateDiv = SPI_BAUDRATE_DIV_256;
    spiConfig.firstBit = SPI_FIRSTBIT_MSB;
    spiConfig.crcPolynomial = 7; // Set CRC polynomial if needed

    SPI_Config(SPI2, &spiConfig);
    SPI_Enable(SPI2);


    
}

bool E_Meter_SPI_TransferByte(uint8_t txData, uint8_t* rxData){
    uint32_t timeout = 100000; // Set a timeout value to prevent infinite loop

    if (rxData == 0)
    {
        return false;
    }


    while(SPI_I2S_ReadStatusFlag(SPI2, SPI_FLAG_TXBE) == RESET)
    {
        if(--timeout == 0)
        {
            return false;
        }
    }

    SPI_I2S_TxData(SPI2, txData); // Send the data

    timeout = 100000; // Reset timeout for RX
    while(SPI_I2S_ReadStatusFlag(SPI2, SPI_FLAG_RXBNE) == RESET)
    {
        if(--timeout == 0)
        {
            return false;
        }
    }

    *rxData = SPI_I2S_RxData(SPI2); // Read the received data

    return true;

}



static void Meter_SPI_DelayUs(uint32_t us)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = (SystemCoreClock / 1000000U) * us;

    while ((uint32_t)(DWT->CYCCNT - start) < cycles)
    {
    }
}




bool E_Meter_SPI_ReadRegister(uint8_t address, uint16_t* value){
    uint8_t dummy=0;
    uint8_t msb = 0;
    uint8_t lsb = 0;
    bool success = false;
    if (value == 0||address>0x7FU)
    {
        return false;
    }

    *value = 0; // Initialize the value to 0

    GPIO_WriteBitValue(GPIOB, GPIO_PIN_12, BIT_RESET); // Set CS low to start SPI transaction
    Meter_SPI_DelayUs(5);

    if(!E_Meter_SPI_TransferByte((uint8_t)(address | 0x80U), &dummy))
    {
        goto finish;


    }
    Meter_SPI_DelayUs(5); // Small delay before reading MSB

    if(!E_Meter_SPI_TransferByte(0x00, &msb))
    {
        goto finish;
    }
    if(!E_Meter_SPI_TransferByte(0x00, &lsb))
    {
        goto finish;
    }

    {
        uint32_t timeout = 100000; // Set a timeout value for the finalization loop

        while(SPI_I2S_ReadStatusFlag(SPI2, SPI_FLAG_BSY) == SET)
        {
            if(--timeout == 0)
            {
                goto finish;
            }
        }
    }

    *value = ((uint16_t)msb << 8) | lsb; // Combine MSB and LSB into the final 16-bit value
    success = true; // Mark the operation as successful before finishing







finish:
    Meter_SPI_DelayUs(5); // Small delay after finishing SPI transaction

    GPIO_WriteBitValue(GPIOB, GPIO_PIN_12, BIT_SET); // Set CS high to end SPI transaction
    Meter_SPI_DelayUs(5); // Small delay after setting CS high
    return success;
}
bool E_Meter_SPI_WriteRegister(uint8_t address, uint16_t value){
    uint8_t dummy = 0;
    bool success = false;
    uint32_t timeout = 100000; // Set a timeout value for the finalization loop

    if(address > 0x7FU)
    {
        return false;
    }

    GPIO_WriteBitValue(GPIOB, GPIO_PIN_12, BIT_RESET); // Set CS low to start SPI transaction
    Meter_SPI_DelayUs(5);

    if(!E_Meter_SPI_TransferByte((uint8_t)(address & 0x7FU), &dummy))
    {
        goto finish;
    }
    Meter_SPI_DelayUs(5); // Small delay before sending MSB
    if(!E_Meter_SPI_TransferByte((uint8_t)(value >> 8), &dummy))
    {
        goto finish;
    }
    if(!E_Meter_SPI_TransferByte((uint8_t)(value & 0xFF), &dummy))
    {
        goto finish;
    }

    while (SPI_I2S_ReadStatusFlag(SPI2,SPI_FLAG_BSY) == SET)
    {
        if(--timeout == 0)
        {
            goto finish;
        }
    }
    success = true; // Mark the operation as successful before finishing

finish:
    Meter_SPI_DelayUs(5); // Small delay after finishing SPI transaction
    GPIO_WriteBitValue(GPIOB, GPIO_PIN_12, BIT_SET); // Set CS high to end SPI transaction
    Meter_SPI_DelayUs(5); // Small delay after setting CS high
    return success;
}




