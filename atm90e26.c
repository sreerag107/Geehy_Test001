#include "atm90e26.h"
#include "e_meter_spi.h"
#include  "evse_timebase.h"

#include <string.h>



/* ATM90E26 Control Registers */
#define ATM90E26_REG_SOFT_RESET    0x00U
#define ATM90E26_REG_SYS_STATUS    0x01U
#define ATM90E26_REG_FUNC_EN       0x02U
#define ATM90E26_REG_SAG_TH        0x03U
#define ATM90E26_REG_LAST_DATA     0x06U

/* ATM90E26 Commands */
#define ATM90E26_CMD_SOFT_RESET    0x789AU
#define ATM90E26_FUNC_EN_VALUE    0x0030U
#define ATM90E26_SAG_TH_VALUE     0x1F2FU



/* ATM90E26 Calibration Block 1 */
#define ATM90E26_REG_CAL_START   0x20U
#define ATM90E26_REG_PLCONST_H   0x21U
#define ATM90E26_REG_PLCONST_L   0x22U
#define ATM90E26_REG_LGAIN      0x23U
#define ATM90E26_REG_MMODE      0x2BU
#define ATM90E26_REG_CS1        0x2CU
#define ATM90E26_REG_LPHI     0x24U
#define ATM90E26_REG_NGAIN    0x25U
#define ATM90E26_REG_NPHI     0x26U

#define ATM90E26_REG_PSTART_TH   0x27U
#define ATM90E26_REG_PNOL_TH     0x28U
#define ATM90E26_REG_QSTART_TH   0x29U
#define ATM90E26_REG_QNOL_TH     0x2AU


/* Calibration values from ESP32 driver */
#define ATM90E26_CAL_START_CMD  0x5678U
#define ATM90E26_MMODE_VALUE    0x9422U
#define ATM90E26_PLCONST_VALUE  2138132UL
#define ATM90E26_LGAIN_VALUE   7481U
#define ATM90E26_PSTART_VALUE   0x08BDU
#define ATM90E26_PNOL_VALUE     0x0000U
#define ATM90E26_QSTART_VALUE   0x0AECU
#define ATM90E26_QNOL_VALUE     0x0000U




/* Measurement Calibration Registers */
#define ATM90E26_REG_ADJ_START   0x30U
#define ATM90E26_REG_UGAIN       0x31U
#define ATM90E26_REG_IGAIN_L     0x32U
#define ATM90E26_REG_IGAIN_N     0x33U

#define ATM90E26_REG_UOFFSET      0x34U
#define ATM90E26_REG_IOFFSET_L    0x35U
#define ATM90E26_REG_IOFFSET_N    0x36U
#define ATM90E26_REG_POFFSET_L    0x37U
#define ATM90E26_REG_QOFFSET_L    0x38U
#define ATM90E26_REG_POFFSET_N    0x39U
#define ATM90E26_REG_QOFFSET_N    0x3AU
#define ATM90E26_REG_CS2          0x3BU



/* Measurement Calibration Values */
#define ATM90E26_ADJ_START_CMD   0x5678U
#define ATM90E26_UGAIN_VALUE     18397U
#define ATM90E26_IGAIN_L_VALUE   36414U //19098 31982
#define ATM90E26_IGAIN_N_VALUE   0x7530U

#define ATM90E26_CAL_FINISH_CMD   0x8765U
#define ATM90E26_CS1_ERROR_MASK  0xC000U
#define ATM90E26_CS2_ERROR_MASK  0x3000U


//Measuremt Registers

#define ATM90E26_REG_URMS   0x49U
#define ATM90E26_REG_IRMS   0x48U
#define ATM90E26_REG_PMEAN    0x4AU
#define ATM90E26_REG_FREQ    0x4CU
#define ATM90E26_REG_PFACTOR    0x4DU


#define ATM90E26_REG_APENERGY   0x40U
#define ATM90E26_PULSE_CONSTANT 3200.0f

// MMODE Register check value
#define ATM90E26_ENSTATUS    0x46U
volatile uint16_t g_meterEnStatus=0;
volatile bool g_meterEnStatusReadOk = false;
volatile uint16_t g_meterRawEnergy = 0;
volatile uint32_t g_meterTotalEnergyCounts = 0;
static bool ATM90E26_ReadRegisterChecked(uint8_t address, uint16_t *value);

bool ATM90E26_Begin(ATM90E26_t *meter){
    if (meter == NULL) {
        return false;
    }

    meter->initFlag = false;
    meter->state=METER_NOT_INITIALIZED;


    memset(&meter->data, 0, sizeof(meter->data));
    meter->data.valid = false;

    meter->spiErrorCount = 0;
    meter->consecutiveMeasurementFailure = 0;
    meter->consecutiveSpiErrors = 0;
    meter->energyAccountingFault = false;
    meter->spiRecoveryCount = 0;

    // meter soft reset

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_SOFT_RESET, ATM90E26_CMD_SOFT_RESET)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    uint32_t startTime = Evse_Time_Millis();// record the start time for soft reset delay
    while((uint32_t)(Evse_Time_Millis() - startTime) < 10U) {
        // wait for 10ms after soft reset
    }
    uint16_t readback = 0;
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_FUNC_EN, ATM90E26_FUNC_EN_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_ReadRegister(ATM90E26_REG_FUNC_EN, &readback)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(readback != ATM90E26_FUNC_EN_VALUE){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_SAG_TH, ATM90E26_SAG_TH_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_CAL_START, ATM90E26_CAL_START_CMD)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_MMODE, ATM90E26_MMODE_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_PLCONST_H, (uint16_t)(ATM90E26_PLCONST_VALUE >> 16))){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_PLCONST_L, (uint16_t)(ATM90E26_PLCONST_VALUE & 0xFFFFUL))){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_LGAIN, ATM90E26_LGAIN_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_LPHI, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_NGAIN, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_NPHI, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_PSTART_TH, ATM90E26_PSTART_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_PNOL_TH, ATM90E26_PNOL_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_QSTART_TH, ATM90E26_QSTART_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_QNOL_TH, ATM90E26_QNOL_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }


    uint8_t sum1 = 0;
    uint8_t xor1 = 0;

    uint8_t regval[] = {

        // MMode (2 bytes)
        (uint8_t)(ATM90E26_MMODE_VALUE >> 8),
        (uint8_t)(ATM90E26_MMODE_VALUE & 0xFFU),

        // PL_Constant (4 bytes)
        (uint8_t)(ATM90E26_PLCONST_VALUE >> 24),
        (uint8_t)((ATM90E26_PLCONST_VALUE >> 16) & 0xFFU),
        (uint8_t)((ATM90E26_PLCONST_VALUE >> 8) & 0xFFU),
        (uint8_t)(ATM90E26_PLCONST_VALUE & 0xFFU),

        // Lgain (2 bytes)
        (uint8_t)(ATM90E26_LGAIN_VALUE >> 8),
        (uint8_t)(ATM90E26_LGAIN_VALUE & 0xFFU),

        // Active startup threshold
        (uint8_t)(ATM90E26_PSTART_VALUE >> 8),
        (uint8_t)(ATM90E26_PSTART_VALUE & 0xFFU),

        // Reactive startup threshold
        (uint8_t)(ATM90E26_QSTART_VALUE >> 8),
        (uint8_t)(ATM90E26_QSTART_VALUE & 0xFFU)

    };

    for(uint8_t i = 0; i < sizeof(regval); i++){
        sum1 += regval[i];
        xor1 ^= regval[i];
    }
    uint16_t checksum1 = ((uint16_t)xor1 << 8) | sum1;

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_CS1, checksum1)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }


    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_ADJ_START, ATM90E26_ADJ_START_CMD)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_UGAIN, ATM90E26_UGAIN_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_IGAIN_L, ATM90E26_IGAIN_L_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_IGAIN_N, ATM90E26_IGAIN_N_VALUE)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    //Caliberation group 2

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_UOFFSET, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_IOFFSET_L, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_IOFFSET_N, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_POFFSET_L, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_QOFFSET_L, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_POFFSET_N, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_QOFFSET_N, 0x0000)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }

    uint8_t sum2 = 0;
    uint8_t xor2 = 0;

    uint8_t regvalues2[] =
    {
        // Ugain
        (uint8_t)(ATM90E26_UGAIN_VALUE >> 8),
        (uint8_t)(ATM90E26_UGAIN_VALUE & 0xFFU),

        // IgainL
        (uint8_t)(ATM90E26_IGAIN_L_VALUE >> 8),
        (uint8_t)(ATM90E26_IGAIN_L_VALUE & 0xFFU),

        // IgainN
        (uint8_t)(ATM90E26_IGAIN_N_VALUE >> 8),
        (uint8_t)(ATM90E26_IGAIN_N_VALUE & 0xFFU)
    };

    for (uint8_t i = 0; i < sizeof(regvalues2); i++)
    {
        sum2 += regvalues2[i];
        xor2 ^= regvalues2[i];
    }

    uint16_t checksum2 =
        ((uint16_t)xor2 << 8) | sum2;

    // Write CS2 checksum
    if (!E_Meter_SPI_WriteRegister(
            ATM90E26_REG_CS2,
            checksum2))
    {
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }


    // Send calibration finish command
    uint16_t status = 0;

    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_CAL_START, ATM90E26_CAL_FINISH_CMD)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    if(!E_Meter_SPI_WriteRegister(ATM90E26_REG_ADJ_START, ATM90E26_CAL_FINISH_CMD)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }


    // Read system status after calibration finish
    if(!E_Meter_SPI_ReadRegister(ATM90E26_REG_SYS_STATUS, &status)){
        meter->state = METER_COMMUNICATION_ERROR;
        return false;
    }
    meter->lastsysstatus = status;

      if ((status & ATM90E26_CS1_ERROR_MASK) != 0U)
    {
        meter->state = METER_CALIBRATION_ERROR;
        return false;
    }

    // Check CS2 checksum
    if ((status & ATM90E26_CS2_ERROR_MASK) != 0U)
    {
        meter->state = METER_CALIBRATION_ERROR;
        return false;
    }

    meter->state = METER_OK;
    meter->initFlag = true;
    return true;

}



bool ATM90E26_ReadVoltage(ATM90E26_t *meter)
{
    uint16_t rawVoltage = 0;

    if (meter == NULL)
    {
        return false;
    }

    if (!meter->initFlag)
    {
        return false;
    }

if (!ATM90E26_ReadRegisterChecked(
        ATM90E26_REG_URMS,
        &rawVoltage))
{
    meter->state = METER_READ_ERROR;
    return false;
}
    meter->rawVoltage = rawVoltage;

    meter->data.voltage = (float)rawVoltage * 0.01f;

    return true;
}
bool ATM90E26_ReadCurrent(ATM90E26_t *meter){
    uint16_t rawCurrent = 0;

    if (meter == NULL)
    {
        return false;
    }

    if (!meter->initFlag)
    {
        return false;
    }

    if (!ATM90E26_ReadRegisterChecked(
            ATM90E26_REG_IRMS,
            &rawCurrent))
    {
        meter->state = METER_READ_ERROR;
        return false;
    }

    meter->data.current = (float)rawCurrent * 0.001f;

    return true;
}

bool ATM90E26_ReadActivePower(ATM90E26_t *meter){
    uint16_t rawPower = 0;

    if (meter == NULL)
    {
        return false;
    }

    if (!meter->initFlag)
    {
        return false;
    }

    if (!ATM90E26_ReadRegisterChecked(
            ATM90E26_REG_PMEAN,
            &rawPower))
    {
        meter->state = METER_READ_ERROR;
        return false;
    }

    meter->data.activePower = (float)((int16_t)rawPower);

    return true;
}

bool ATM90E26_ReadFrequency(ATM90E26_t *meter){
    uint16_t rawFrequency = 0;

    if (meter == NULL)
    {
        return false;
    }

    if (!meter->initFlag)
    {
        return false;
    }

    if (!ATM90E26_ReadRegisterChecked(
            ATM90E26_REG_FREQ,
            &rawFrequency))
    {
        meter->state = METER_READ_ERROR;
        return false;
    }

    meter->data.frequency = (float)rawFrequency * 0.01f;

    return true;
}

bool ATM90E26_ReadPowerFactor(ATM90E26_t *meter){
    uint16_t rawPowerFactor = 0;

    if (meter == NULL)
    {
        return false;
    }

    if (!meter->initFlag)
    {
        return false;
    }

    if (!ATM90E26_ReadRegisterChecked(
            ATM90E26_REG_PFACTOR,
            &rawPowerFactor))
    {
        meter->state = METER_READ_ERROR;
        return false;
    }

    if (rawPowerFactor & 0x8000){
        meter->data.powerFactor = -((float)(rawPowerFactor & 0x7FFF))*0.001f;
    }
    else{

        meter->data.powerFactor = (float)rawPowerFactor * 0.001f;
    }


    return true;
}

bool ATM90E26_ReadEnergy(ATM90E26_t *meter)
{
    uint16_t rawEnergy = 0;

    if (meter == NULL)
    {
        return false;
    }

    if (!meter->initFlag || meter->energyAccountingFault)
    {
        return false;
    }

    // Read forward active energy
    if (!ATM90E26_ReadRegisterChecked(
            ATM90E26_REG_APENERGY,
            &rawEnergy))
    {
        meter->energyAccountingFault = true;
        meter->state = METER_READ_ERROR;
        return false;
    }

    // Convert accumulated pulses to kWh
    g_meterRawEnergy = rawEnergy;
    g_meterTotalEnergyCounts += rawEnergy;
    float newEnergyKWh =
        (float)rawEnergy /
        (ATM90E26_PULSE_CONSTANT * 10.0f);

    // Accumulate total energy
    meter->data.energyKWh += newEnergyKWh;

    return true;
}

bool ATM90E26_ReadMeasurement(ATM90E26_t *meter)
{
    if (meter == NULL)
    {
        return false;
    }
    g_meterEnStatusReadOk = false;
    
    meter->data.valid = false;

    if (!meter->initFlag)
    {
        meter->state = METER_NOT_INITIALIZED;
        return false;
    }
    if (meter->energyAccountingFault)
    {
        meter->state = METER_READ_ERROR;
        return false;
    }
    if (!ATM90E26_CheckCommunication(meter))
    {
        return false;
    }
    
    if (!ATM90E26_ReadVoltage(meter))
    {
        return false;
    }

    if (!ATM90E26_ReadCurrent(meter))
    {
        return false;
    }

    if (!ATM90E26_ReadActivePower(meter))
    {
        return false;
    }

    if (!ATM90E26_ReadFrequency(meter))
    {
        return false;
    }

    if (!ATM90E26_ReadPowerFactor(meter))
    {
        return false;
    }

    if (!ATM90E26_ReadEnergy(meter))
    {
        return false;
    }
    uint16_t enStatus = 0;

    if (ATM90E26_ReadRegisterChecked(
        ATM90E26_ENSTATUS, &enStatus))
    {
    g_meterEnStatus = enStatus;
    g_meterEnStatusReadOk = true;
    }
    meter->data.valid = true;
    meter->state = METER_OK;
    return true;
}

bool ATM90E26_CheckCommunication(ATM90E26_t *meter)
{
    uint16_t value = 0;

    if (meter == NULL)
        return false;

    if (!meter->initFlag)
        return false;

    if (!ATM90E26_ReadRegisterChecked(
             ATM90E26_REG_FUNC_EN, &value))
    {
        meter->state = METER_READ_ERROR;
        return false;
    }

    if (value != 0x0030U)
    {
        meter->state = METER_READ_ERROR;
        return false;
    }

    return true;
}

static bool ATM90E26_ReadRegisterChecked(
    uint8_t address,
    uint16_t *value)
{
    uint16_t readValue = 0;
    uint16_t lastData = 0;

    if (value == NULL)
    {
        return false;
    }

    if (address == ATM90E26_REG_LAST_DATA)
    {
        return false;
    }

    // Step 1: Read requested register
    if (!E_Meter_SPI_ReadRegister(address, &readValue))
    {
        return false;
    }

    // Step 2: Read LastData immediately
    if (!E_Meter_SPI_ReadRegister(
            ATM90E26_REG_LAST_DATA, &lastData))
    {
        return false;
    }

    // Step 3: Compare the two values
    if (readValue != lastData)
    {
        return false;
    }

    // Step 4: Return verified value
    *value = readValue;

    return true;
}





