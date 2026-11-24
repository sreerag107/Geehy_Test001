#ifndef ATM90E26_H
#define ATM90E26_H

#include <stdint.h>
#include <stdbool.h>


typedef struct {
    float voltage;
    float current;
    float activePower;
    float powerFactor;
    float energyKWh;
    float frequency;
    bool valid;
}MeterData;

typedef enum {
    METER_NOT_INITIALIZED=0,
    METER_COMMUNICATION_ERROR,
    METER_READ_ERROR,
    METER_OK,
    METER_CALIBRATION_ERROR


}MeterState;


typedef struct {
    MeterData data;
    bool initFlag;
    MeterState state;
    uint32_t spiErrorCount;
    uint32_t spiRecoveryCount;

    uint8_t consecutiveSpiErrors;
    uint8_t consecutiveMeasurementFailure;
    uint16_t lastsysstatus;
    uint16_t rawVoltage;

    bool energyAccountingFault;
}ATM90E26_t;



bool ATM90E26_Begin(ATM90E26_t *meter);

bool ATM90E26_ReadMeasurement(ATM90E26_t *meter);

MeterData ATM90E26_GetMeterData(const ATM90E26_t *meter);

bool ATM90E26_ReadVoltage(ATM90E26_t *meter);
bool ATM90E26_ReadCurrent(ATM90E26_t *meter);
bool ATM90E26_ReadActivePower(ATM90E26_t *meter);
bool ATM90E26_ReadFrequency(ATM90E26_t *meter);
bool ATM90E26_ReadPowerFactor(ATM90E26_t *meter);
bool ATM90E26_ReadEnergy(ATM90E26_t *meter);
bool ATM90E26_CheckCommunication(ATM90E26_t *meter);
//static bool ATM90E26_ReadRegisterChecked(uint8_t address, uint16_t *value);
#endif // ATM90E26_H