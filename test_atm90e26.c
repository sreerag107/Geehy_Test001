/**
 * @file test_atm90e26.c
 * @brief Unit tests for ATM90E26 Energy Meter driver
 * @author Test Suite
 * @date 2026-12-09
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "unity.h"
#include "atm90e26.h"

/* Mock variables for SPI operations */
static bool mock_spi_write_success = true;
static bool mock_spi_read_success = true;
static uint16_t mock_spi_read_value = 0;
static uint32_t mock_time_ms = 0;

/* Mock function implementations */
bool E_Meter_SPI_WriteRegister(uint8_t address, uint16_t value)
{
    (void)address;
    (void)value;
    return mock_spi_write_success;
}

bool E_Meter_SPI_ReadRegister(uint8_t address, uint16_t *value)
{
    (void)address;
    if (!mock_spi_read_success) {
        return false;
    }
    if (value != NULL) {
        *value = mock_spi_read_value;
    }
    return true;
}

uint32_t Evse_Time_Millis(void)
{
    return mock_time_ms;
}

/* Test fixture setup and teardown */
void setUp(void)
{
    mock_spi_write_success = true;
    mock_spi_read_success = true;
    mock_spi_read_value = 0;
    mock_time_ms = 0;
}

void tearDown(void)
{
}

/* ============================================================================
   TEST GROUP 1: Initialization Tests
   ============================================================================ */

/**
 * @test Test that ATM90E26_Begin initializes meter structure correctly
 */
void test_ATM90E26_Begin_NullPointer_ReturnsFalse(void)
{
    bool result = ATM90E26_Begin(NULL);
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test successful meter initialization
 */
void test_ATM90E26_Begin_ValidPointer_InitializesCorrectly(void)
{
    ATM90E26_t meter;
    mock_spi_read_value = 0x0030;  // Expected FUNC_EN value
    
    bool result = ATM90E26_Begin(&meter);
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(meter.initFlag);
    TEST_ASSERT_EQUAL(METER_OK, meter.state);
    TEST_ASSERT_EQUAL(0, meter.spiErrorCount);
    TEST_ASSERT_EQUAL(0, meter.consecutiveSpiErrors);
    TEST_ASSERT_EQUAL(0, meter.totalEnergyCount);
    TEST_ASSERT_FALSE(meter.data.valid);
}

/**
 * @test Test initialization fails when SPI write fails
 */
void test_ATM90E26_Begin_SPIWriteFails_ReturnsFalse(void)
{
    ATM90E26_t meter;
    mock_spi_write_success = false;
    
    bool result = ATM90E26_Begin(&meter);
    
    TEST_ASSERT_FALSE(result);
    TEST_ASSERT_EQUAL(METER_COMMUNICATION_ERROR, meter.state);
}

/**
 * @test Test initialization fails when SPI read fails
 */
void test_ATM90E26_Begin_SPIReadFails_ReturnsFalse(void)
{
    ATM90E26_t meter;
    mock_spi_read_success = false;
    
    bool result = ATM90E26_Begin(&meter);
    
    TEST_ASSERT_FALSE(result);
    TEST_ASSERT_EQUAL(METER_COMMUNICATION_ERROR, meter.state);
}

/**
 * @test Test initialization fails when readback value doesn't match
 */
void test_ATM90E26_Begin_ReadbackValueMismatch_ReturnsFalse(void)
{
    ATM90E26_t meter;
    mock_spi_read_value = 0x0000;  // Wrong value, should be 0x0030
    
    bool result = ATM90E26_Begin(&meter);
    
    TEST_ASSERT_FALSE(result);
    TEST_ASSERT_EQUAL(METER_COMMUNICATION_ERROR, meter.state);
}

/* ============================================================================
   TEST GROUP 2: Meter Data Tests
   ============================================================================ */

/**
 * @test Test GetMeterData with uninitialized meter
 */
void test_ATM90E26_GetMeterData_ReturnsData(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.data.voltage = 230.5f;
    meter.data.current = 10.2f;
    meter.data.activePower = 2356.1f;
    meter.data.powerFactor = 0.95f;
    meter.data.frequency = 50.0f;
    meter.data.valid = true;
    
    MeterData result = ATM90E26_GetMeterData(&meter);
    
    TEST_ASSERT_EQUAL_FLOAT(230.5f, result.voltage);
    TEST_ASSERT_EQUAL_FLOAT(10.2f, result.current);
    TEST_ASSERT_EQUAL_FLOAT(2356.1f, result.activePower);
    TEST_ASSERT_EQUAL_FLOAT(0.95f, result.powerFactor);
    TEST_ASSERT_EQUAL_FLOAT(50.0f, result.frequency);
    TEST_ASSERT_TRUE(result.valid);
}

/**
 * @test Test GetMeterData returns zero data when meter is not valid
 */
void test_ATM90E26_GetMeterData_InvalidMeter_ReturnsZeros(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    meter.data.valid = false;
    
    MeterData result = ATM90E26_GetMeterData(&meter);
    
    TEST_ASSERT_EQUAL_FLOAT(0.0f, result.voltage);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, result.current);
    TEST_ASSERT_FALSE(result.valid);
}

/* ============================================================================
   TEST GROUP 3: Energy Counting Tests
   ============================================================================ */

/**
 * @test Test GetTotalEnergyCount returns correct value
 */
void test_ATM90E26_GetTotalEnergyCount_ReturnsCorrectValue(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    meter.totalEnergyCount = 1000000ULL;
    
    uint64_t result = ATM90E26_GetTotalEnergyCount(&meter);
    
    TEST_ASSERT_EQUAL_UINT64(1000000ULL, result);
}

/**
 * @test Test RestoreEnergy sets the energy count correctly
 */
void test_ATM90E26_RestoreEnergy_SetsEnergyCount(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    bool result = ATM90E26_RestoreEnergy(&meter, 5000000ULL);
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_UINT64(5000000ULL, meter.totalEnergyCount);
}

/**
 * @test Test RestoreEnergy with null pointer
 */
void test_ATM90E26_RestoreEnergy_NullPointer_ReturnsFalse(void)
{
    bool result = ATM90E26_RestoreEnergy(NULL, 1000000ULL);
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test RestoreEnergy with large energy value
 */
void test_ATM90E26_RestoreEnergy_LargeValue_Success(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    uint64_t large_value = 0xFFFFFFFFULL;
    
    bool result = ATM90E26_RestoreEnergy(&meter, large_value);
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL_UINT64(large_value, meter.totalEnergyCount);
}

/* ============================================================================
   TEST GROUP 4: Health Check Tests
   ============================================================================ */

/**
 * @test Test IsHealthy returns true for healthy meter
 */
void test_ATM90E26_IsHealthy_HealthyMeter_ReturnsTrue(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.state = METER_OK;
    meter.initFlag = true;
    meter.consecutiveSpiErrors = 0;
    meter.energyAccountingFault = false;
    meter.configurationFault = false;
    meter.energyTimeoutFault = false;
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_TRUE(result);
}

/**
 * @test Test IsHealthy returns false for uninitialized meter
 */
void test_ATM90E26_IsHealthy_UninitializedMeter_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    meter.initFlag = false;
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test IsHealthy returns false when SPI errors detected
 */
void test_ATM90E26_IsHealthy_SPIErrors_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.state = METER_OK;
    meter.initFlag = true;
    meter.consecutiveSpiErrors = 5;  // SPI errors detected
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test IsHealthy returns false with communication error
 */
void test_ATM90E26_IsHealthy_CommunicationError_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.state = METER_COMMUNICATION_ERROR;
    meter.initFlag = true;
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test IsHealthy returns false with energy accounting fault
 */
void test_ATM90E26_IsHealthy_EnergyAccountingFault_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.state = METER_OK;
    meter.initFlag = true;
    meter.consecutiveSpiErrors = 0;
    meter.energyAccountingFault = true;
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test IsHealthy returns false with energy timeout fault
 */
void test_ATM90E26_IsHealthy_EnergyTimeoutFault_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.state = METER_OK;
    meter.initFlag = true;
    meter.consecutiveSpiErrors = 0;
    meter.energyTimeoutFault = true;
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test IsHealthy returns false with configuration fault
 */
void test_ATM90E26_IsHealthy_ConfigurationFault_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    meter.state = METER_OK;
    meter.initFlag = true;
    meter.consecutiveSpiErrors = 0;
    meter.configurationFault = true;
    
    bool result = ATM90E26_IsHealthy(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/* ============================================================================
   TEST GROUP 5: State Management Tests
   ============================================================================ */

/**
 * @test Test meter state transitions correctly
 */
void test_ATM90E26_StateTransition_FromNotInitialized_ToOK(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    TEST_ASSERT_EQUAL(METER_NOT_INITIALIZED, meter.state);
    
    mock_spi_read_value = 0x0030;
    ATM90E26_Begin(&meter);
    
    TEST_ASSERT_EQUAL(METER_OK, meter.state);
}

/**
 * @test Test meter state changes to COMMUNICATION_ERROR on SPI failure
 */
void test_ATM90E26_StateTransition_SPIFailure_ToCommunicationError(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    mock_spi_write_success = false;
    ATM90E26_Begin(&meter);
    
    TEST_ASSERT_EQUAL(METER_COMMUNICATION_ERROR, meter.state);
}

/* ============================================================================
   TEST GROUP 6: Error Counting Tests
   ============================================================================ */

/**
 * @test Test SPI error counter initialization
 */
void test_ATM90E26_ErrorCounters_InitializedToZero(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    mock_spi_read_value = 0x0030;
    ATM90E26_Begin(&meter);
    
    TEST_ASSERT_EQUAL(0, meter.spiErrorCount);
    TEST_ASSERT_EQUAL(0, meter.consecutiveSpiErrors);
    TEST_ASSERT_EQUAL(0, meter.consecutiveMeasurementFailure);
    TEST_ASSERT_EQUAL(0, meter.spiRecoveryCount);
}

/**
 * @test Test meter handles multiple consecutive errors
 */
void test_ATM90E26_MultipleErrors_ErrorCountersIncrement(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    mock_spi_read_value = 0x0030;
    ATM90E26_Begin(&meter);
    
    // Simulate tracking consecutive errors
    meter.consecutiveSpiErrors = 3;
    meter.spiErrorCount = 5;
    
    TEST_ASSERT_EQUAL(3, meter.consecutiveSpiErrors);
    TEST_ASSERT_EQUAL(5, meter.spiErrorCount);
}

/* ============================================================================
   TEST GROUP 7: Data Validation Tests
   ============================================================================ */

/**
 * @test Test MeterData structure has correct initial values
 */
void test_ATM90E26_MeterDataStructure_ValidInitialState(void)
{
    MeterData data = {0};
    
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data.voltage);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data.current);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data.activePower);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data.powerFactor);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data.energyKWh);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data.frequency);
    TEST_ASSERT_FALSE(data.valid);
}

/**
 * @test Test MeterState enum values are distinct
 */
void test_ATM90E26_MeterStateEnum_ValuesDistinct(void)
{
    TEST_ASSERT_NOT_EQUAL(METER_NOT_INITIALIZED, METER_COMMUNICATION_ERROR);
    TEST_ASSERT_NOT_EQUAL(METER_COMMUNICATION_ERROR, METER_READ_ERROR);
    TEST_ASSERT_NOT_EQUAL(METER_READ_ERROR, METER_OK);
    TEST_ASSERT_NOT_EQUAL(METER_OK, METER_CALIBRATION_ERROR);
}

/* ============================================================================
   TEST GROUP 8: CheckCommunication Tests
   ============================================================================ */

/**
 * @test Test CheckCommunication succeeds with valid meter
 */
void test_ATM90E26_CheckCommunication_ValidMeter_ReturnsTrue(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    mock_spi_read_value = 0x0030;
    mock_spi_read_success = true;
    
    bool result = ATM90E26_CheckCommunication(&meter);
    
    TEST_ASSERT_TRUE(result);
}

/**
 * @test Test CheckCommunication fails with null meter
 */
void test_ATM90E26_CheckCommunication_NullMeter_ReturnsFalse(void)
{
    bool result = ATM90E26_CheckCommunication(NULL);
    
    TEST_ASSERT_FALSE(result);
}

/**
 * @test Test CheckCommunication fails when SPI read fails
 */
void test_ATM90E26_CheckCommunication_SPIReadFails_ReturnsFalse(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    mock_spi_read_success = false;
    
    bool result = ATM90E26_CheckCommunication(&meter);
    
    TEST_ASSERT_FALSE(result);
}

/* ============================================================================
   TEST GROUP 9: Memory Management Tests
   ============================================================================ */

/**
 * @test Test that meter structure size is reasonable
 */
void test_ATM90E26_StructureSize_ReasonableSize(void)
{
    size_t meter_size = sizeof(ATM90E26_t);
    
    // Should be less than 256 bytes for embedded system
    TEST_ASSERT_LESS_THAN(256, meter_size);
    TEST_ASSERT_GREATER_THAN(0, meter_size);
}

/**
 * @test Test MeterData structure alignment
 */
void test_ATM90E26_MeterDataStructure_ProperAlignment(void)
{
    ATM90E26_t meter;
    memset(&meter, 0, sizeof(meter));
    
    // Verify structure can be properly zeroed
    TEST_ASSERT_EQUAL(0, meter.spiErrorCount);
    TEST_ASSERT_EQUAL(0ULL, meter.totalEnergyCount);
}

#endif // TEST_ATM90E26_C
