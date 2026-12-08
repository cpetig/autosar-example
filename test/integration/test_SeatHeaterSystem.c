/**
 * @file test_SeatHeaterSystem.c
 * @brief Integration tests: all SWCs of SeatHeaterComposition running on the
 *        virtual RTE against a thermal seat model.
 */
#include "unity.h"
#include "VirtualRte.h"

#define BATTERY_OK_MV   13000U
#define ADC_OPEN        4095U

static void PowerUp(void)
{
  VRte_SetVehicleState(BATTERY_OK_MV, TRUE);
  VRte_RunMs(200U);  /* let the controller leave INHIBITED */
}

static void PressTimes(uint8 n)
{
  uint8 i;
  for (i = 0U; i < n; i++)
  {
    VRte_PressButton();
  }
}

void setUp(void)
{
  VRte_Init();
}

void tearDown(void)
{
}

/* ------------------------------------------------------------------------ */

void test_StartupIsInhibitedUntilIgnitionOn(void)
{
  VRte_RunMs(500U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_INHIBITED, VRte_GetHeaterState());

  PowerUp();
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_OFF, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(0U, VRte_GetPwm());
}

void test_ButtonPressHeatsSeatToLowTarget(void)
{
  PowerUp();
  PressTimes(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, VRte_GetRequestedLevel());

  VRte_RunMs(200U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, VRte_GetActiveLevel());
  TEST_ASSERT_TRUE(VRte_GetPwm() > 0U);

  VRte_RunMs(120000U);  /* 2 minutes */
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 30.0f, VRte_GetPlantTemperature());
}

void test_SoftStartLimitsPwmRamp(void)
{
  DutyCycle_T previous;
  uint8 i;

  PowerUp();
  VRte_PressButton();  /* LOW: cold seat -> large step in demand */
  previous = VRte_GetPwm();
  TEST_ASSERT_TRUE(previous <= 20U);
  for (i = 0U; i < 10U; i++)
  {
    VRte_RunMs(100U);
    TEST_ASSERT_TRUE(VRte_GetPwm() <= (DutyCycle_T)(previous + 20U));
    previous = VRte_GetPwm();
  }
  TEST_ASSERT_EQUAL_UINT8(VRte_GetCtrlDuty(), VRte_GetPwm());  /* ramp has caught up */
}

void test_HighLevelReachesHighTarget(void)
{
  PowerUp();
  PressTimes(3U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, VRte_GetRequestedLevel());

  VRte_RunMs(180000U);  /* 3 minutes */
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, VRte_GetActiveLevel());
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 40.0f, VRte_GetPlantTemperature());
}

void test_FourthPressSwitchesOff(void)
{
  PowerUp();
  PressTimes(4U);
  VRte_RunMs(200U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, VRte_GetRequestedLevel());
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_OFF, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(0U, VRte_GetPwm());
}

void test_HighLevelStepsDownAfterMaxTime(void)
{
  HeaterConfig_T cfg;

  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Cfg_GetConfig(&cfg));
  cfg.MaxHighLevelTime = 60U;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Cfg_SetConfig(&cfg));

  PowerUp();
  PressTimes(3U);
  VRte_RunMs(50000U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, VRte_GetActiveLevel());
  VRte_RunMs(15000U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, VRte_GetActiveLevel());
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, VRte_GetRequestedLevel());

  VRte_RunMs(240000U);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 30.0f, VRte_GetPlantTemperature());
}

void test_OpenCircuitSensorLatchesFaultAndSwitchesOff(void)
{
  HeaterFaultStatus_T diag;

  PowerUp();
  PressTimes(2U);
  VRte_RunMs(5000U);
  TEST_ASSERT_TRUE(VRte_GetPwm() > 0U);

  VRte_OverrideAdc(TRUE, ADC_OPEN);
  VRte_RunMs(500U);  /* 3 samples debounce in the sensor + 1 controller cycle */

  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(0U, VRte_GetPwm());
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, VRte_GetRequestedLevel());  /* HMI dropped request */

  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Diag_GetFaultStatus(&diag));
  TEST_ASSERT_EQUAL_HEX8(FAULT_SENSOR_BflMask, diag.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, diag.FaultCounter);

  /* clearing is refused while the sensor is still open */
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterDiagnostics_I_E_NOT_OK, VRte_Diag_ClearFaults());

  /* repair: fault stays latched until cleared */
  VRte_OverrideAdc(FALSE, 0U);
  VRte_RunMs(500U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, VRte_GetHeaterState());

  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Diag_ClearFaults());
  VRte_RunMs(200U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_OFF, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Diag_GetFaultStatus(&diag));
  TEST_ASSERT_EQUAL_HEX8(0U, diag.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, diag.FaultCounter);  /* history kept */

  /* the heater can be used again */
  PressTimes(1U);
  VRte_RunMs(500U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, VRte_GetHeaterState());
}

void test_SensorAliveTimeoutLatchesSensorFault(void)
{
  HeaterFaultStatus_T diag;

  PowerUp();
  PressTimes(1U);
  VRte_RunMs(1000U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, VRte_GetHeaterState());

  VRte_SetSensorScheduled(FALSE);
  VRte_RunMs(400U);  /* still within the 0.5 s alive timeout */
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, VRte_GetHeaterState());

  VRte_RunMs(300U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(0U, VRte_GetPwm());
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Diag_GetFaultStatus(&diag));
  TEST_ASSERT_EQUAL_HEX8(FAULT_SENSOR_BflMask, diag.FaultFlags);
}

void test_OverTemperatureLatchesFault(void)
{
  HeaterFaultStatus_T diag;

  PowerUp();
  PressTimes(1U);
  VRte_RunMs(1000U);

  VRte_SetPlantTemperature(56.0f);  /* e.g. external heat source */
  VRte_RunMs(200U);

  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Diag_GetFaultStatus(&diag));
  TEST_ASSERT_BITS_HIGH(FAULT_OVERTEMP_BflMask, diag.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterDiagnostics_I_E_NOT_OK, VRte_Diag_ClearFaults());

  VRte_RunMs(600000U);  /* seat cools down passively */
  TEST_ASSERT_TRUE(VRte_GetPlantTemperature() < 55.0f);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Diag_ClearFaults());
}

void test_IgnitionOffInhibitsAndDropsRequest(void)
{
  PowerUp();
  PressTimes(2U);
  VRte_RunMs(1000U);
  TEST_ASSERT_TRUE(VRte_GetPwm() > 0U);

  VRte_SetVehicleState(BATTERY_OK_MV, FALSE);
  VRte_RunMs(200U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_INHIBITED, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(0U, VRte_GetPwm());
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, VRte_GetRequestedLevel());
}

void test_UndervoltageInhibits(void)
{
  PowerUp();
  PressTimes(1U);
  VRte_RunMs(1000U);

  VRte_SetVehicleState(11000U, TRUE);
  VRte_RunMs(200U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_INHIBITED, VRte_GetHeaterState());
  TEST_ASSERT_EQUAL_UINT8(0U, VRte_GetPwm());
}

void test_ConfigChangeMovesSetpoint(void)
{
  HeaterConfig_T cfg;

  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Cfg_GetConfig(&cfg));
  cfg.TargetTempLow = 250;  /* 25.0 degC */
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Cfg_SetConfig(&cfg));

  PowerUp();
  PressTimes(1U);
  VRte_RunMs(120000U);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 25.0f, VRte_GetPlantTemperature());
}

void test_InvalidConfigIsRejectedAndIgnored(void)
{
  HeaterConfig_T cfg;
  HeaterConfig_T readBack;

  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Cfg_GetConfig(&cfg));
  cfg.TargetTempHigh = 800;  /* 80 degC - far too hot */
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterConfig_I_E_INVALID_PARAM, VRte_Cfg_SetConfig(&cfg));

  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, VRte_Cfg_GetConfig(&readBack));
  TEST_ASSERT_EQUAL_INT16(400, readBack.TargetTempHigh);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_StartupIsInhibitedUntilIgnitionOn);
  RUN_TEST(test_ButtonPressHeatsSeatToLowTarget);
  RUN_TEST(test_SoftStartLimitsPwmRamp);
  RUN_TEST(test_HighLevelReachesHighTarget);
  RUN_TEST(test_FourthPressSwitchesOff);
  RUN_TEST(test_HighLevelStepsDownAfterMaxTime);
  RUN_TEST(test_OpenCircuitSensorLatchesFaultAndSwitchesOff);
  RUN_TEST(test_SensorAliveTimeoutLatchesSensorFault);
  RUN_TEST(test_OverTemperatureLatchesFault);
  RUN_TEST(test_IgnitionOffInhibitsAndDropsRequest);
  RUN_TEST(test_UndervoltageInhibits);
  RUN_TEST(test_ConfigChangeMovesSetpoint);
  RUN_TEST(test_InvalidConfigIsRejectedAndIgnored);
  return UNITY_END();
}
