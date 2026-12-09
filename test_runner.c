/**
 * @file test_runner.c
 * @brief Unity Test Runner for ATM90E26 Energy Meter Tests
 * @author Test Suite
 * @date 2026-12-09
 */

#include "unity.h"
#include <stdio.h>

/* Forward declarations of test functions */
extern void setUp(void);
extern void tearDown(void);

/* Initialization Tests */
extern void test_ATM90E26_Begin_NullPointer_ReturnsFalse(void);
extern void test_ATM90E26_Begin_ValidPointer_InitializesCorrectly(void);
extern void test_ATM90E26_Begin_SPIWriteFails_ReturnsFalse(void);
extern void test_ATM90E26_Begin_SPIReadFails_ReturnsFalse(void);
extern void test_ATM90E26_Begin_ReadbackValueMismatch_ReturnsFalse(void);

/* Meter Data Tests */
extern void test_ATM90E26_GetMeterData_ReturnsData(void);
extern void test_ATM90E26_GetMeterData_InvalidMeter_ReturnsZeros(void);

/* Energy Counting Tests */
extern void test_ATM90E26_GetTotalEnergyCount_ReturnsCorrectValue(void);
extern void test_ATM90E26_RestoreEnergy_SetsEnergyCount(void);
extern void test_ATM90E26_RestoreEnergy_NullPointer_ReturnsFalse(void);
extern void test_ATM90E26_RestoreEnergy_LargeValue_Success(void);

/* Health Check Tests */
extern void test_ATM90E26_IsHealthy_HealthyMeter_ReturnsTrue(void);
extern void test_ATM90E26_IsHealthy_UninitializedMeter_ReturnsFalse(void);
extern void test_ATM90E26_IsHealthy_SPIErrors_ReturnsFalse(void);
extern void test_ATM90E26_IsHealthy_CommunicationError_ReturnsFalse(void);
extern void test_ATM90E26_IsHealthy_EnergyAccountingFault_ReturnsFalse(void);
extern void test_ATM90E26_IsHealthy_EnergyTimeoutFault_ReturnsFalse(void);
extern void test_ATM90E26_IsHealthy_ConfigurationFault_ReturnsFalse(void);

/* State Management Tests */
extern void test_ATM90E26_StateTransition_FromNotInitialized_ToOK(void);
extern void test_ATM90E26_StateTransition_SPIFailure_ToCommunicationError(void);

/* Error Counting Tests */
extern void test_ATM90E26_ErrorCounters_InitializedToZero(void);
extern void test_ATM90E26_MultipleErrors_ErrorCountersIncrement(void);

/* Data Validation Tests */
extern void test_ATM90E26_MeterDataStructure_ValidInitialState(void);
extern void test_ATM90E26_MeterStateEnum_ValuesDistinct(void);

/* CheckCommunication Tests */
extern void test_ATM90E26_CheckCommunication_ValidMeter_ReturnsTrue(void);
extern void test_ATM90E26_CheckCommunication_NullMeter_ReturnsFalse(void);
extern void test_ATM90E26_CheckCommunication_SPIReadFails_ReturnsFalse(void);

/* Memory Management Tests */
extern void test_ATM90E26_StructureSize_ReasonableSize(void);
extern void test_ATM90E26_MeterDataStructure_ProperAlignment(void);

int main(void)
{
    UNITY_BEGIN();

    printf("\n========== INITIALIZATION TESTS ==========\n");
    RUN_TEST(test_ATM90E26_Begin_NullPointer_ReturnsFalse);
    RUN_TEST(test_ATM90E26_Begin_ValidPointer_InitializesCorrectly);
    RUN_TEST(test_ATM90E26_Begin_SPIWriteFails_ReturnsFalse);
    RUN_TEST(test_ATM90E26_Begin_SPIReadFails_ReturnsFalse);
    RUN_TEST(test_ATM90E26_Begin_ReadbackValueMismatch_ReturnsFalse);

    printf("\n========== METER DATA TESTS ==========\n");
    RUN_TEST(test_ATM90E26_GetMeterData_ReturnsData);
    RUN_TEST(test_ATM90E26_GetMeterData_InvalidMeter_ReturnsZeros);

    printf("\n========== ENERGY COUNTING TESTS ==========\n");
    RUN_TEST(test_ATM90E26_GetTotalEnergyCount_ReturnsCorrectValue);
    RUN_TEST(test_ATM90E26_RestoreEnergy_SetsEnergyCount);
    RUN_TEST(test_ATM90E26_RestoreEnergy_NullPointer_ReturnsFalse);
    RUN_TEST(test_ATM90E26_RestoreEnergy_LargeValue_Success);

    printf("\n========== HEALTH CHECK TESTS ==========\n");
    RUN_TEST(test_ATM90E26_IsHealthy_HealthyMeter_ReturnsTrue);
    RUN_TEST(test_ATM90E26_IsHealthy_UninitializedMeter_ReturnsFalse);
    RUN_TEST(test_ATM90E26_IsHealthy_SPIErrors_ReturnsFalse);
    RUN_TEST(test_ATM90E26_IsHealthy_CommunicationError_ReturnsFalse);
    RUN_TEST(test_ATM90E26_IsHealthy_EnergyAccountingFault_ReturnsFalse);
    RUN_TEST(test_ATM90E26_IsHealthy_EnergyTimeoutFault_ReturnsFalse);
    RUN_TEST(test_ATM90E26_IsHealthy_ConfigurationFault_ReturnsFalse);

    printf("\n========== STATE MANAGEMENT TESTS ==========\n");
    RUN_TEST(test_ATM90E26_StateTransition_FromNotInitialized_ToOK);
    RUN_TEST(test_ATM90E26_StateTransition_SPIFailure_ToCommunicationError);

    printf("\n========== ERROR COUNTING TESTS ==========\n");
    RUN_TEST(test_ATM90E26_ErrorCounters_InitializedToZero);
    RUN_TEST(test_ATM90E26_MultipleErrors_ErrorCountersIncrement);

    printf("\n========== DATA VALIDATION TESTS ==========\n");
    RUN_TEST(test_ATM90E26_MeterDataStructure_ValidInitialState);
    RUN_TEST(test_ATM90E26_MeterStateEnum_ValuesDistinct);

    printf("\n========== COMMUNICATION TESTS ==========\n");
    RUN_TEST(test_ATM90E26_CheckCommunication_ValidMeter_ReturnsTrue);
    RUN_TEST(test_ATM90E26_CheckCommunication_NullMeter_ReturnsFalse);
    RUN_TEST(test_ATM90E26_CheckCommunication_SPIReadFails_ReturnsFalse);

    printf("\n========== MEMORY MANAGEMENT TESTS ==========\n");
    RUN_TEST(test_ATM90E26_StructureSize_ReasonableSize);
    RUN_TEST(test_ATM90E26_MeterDataStructure_ProperAlignment);

    return UNITY_END();
}
