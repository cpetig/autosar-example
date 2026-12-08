#include "unity.h"
#include "Rte_HeaterConfigMgr.h"

static HeaterConfig_T defaults(void)
{
  HeaterConfig_T c;
  c.TargetTempLow     = 300;
  c.TargetTempMedium  = 350;
  c.TargetTempHigh    = 400;
  c.OverTempLimit     = 550;
  c.MaxHighLevelTime  = 1800U;
  c.MinBatteryVoltage = 11500U;
  return c;
}

static void assert_cfg_equal(const HeaterConfig_T *e, const HeaterConfig_T *a)
{
  TEST_ASSERT_EQUAL_INT16(e->TargetTempLow, a->TargetTempLow);
  TEST_ASSERT_EQUAL_INT16(e->TargetTempMedium, a->TargetTempMedium);
  TEST_ASSERT_EQUAL_INT16(e->TargetTempHigh, a->TargetTempHigh);
  TEST_ASSERT_EQUAL_INT16(e->OverTempLimit, a->OverTempLimit);
  TEST_ASSERT_EQUAL_UINT16(e->MaxHighLevelTime, a->MaxHighLevelTime);
  TEST_ASSERT_EQUAL_UINT16(e->MinBatteryVoltage, a->MinBatteryVoltage);
}

static void assert_active_is_default(void)
{
  HeaterConfig_T d = defaults();
  HeaterConfig_T got;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, HeaterConfigMgr_GetConfig(&got));
  assert_cfg_equal(&d, &got);
}

static void assert_rejected(const HeaterConfig_T *c)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterConfig_I_E_INVALID_PARAM, HeaterConfigMgr_SetConfig(c));
  assert_active_is_default();
}

/** Accept c, verify Get returns it, then restore defaults via Init. */
static void assert_accepted(const HeaterConfig_T *c)
{
  HeaterConfig_T got;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, HeaterConfigMgr_SetConfig(c));
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, HeaterConfigMgr_GetConfig(&got));
  assert_cfg_equal(c, &got);
  HeaterConfigMgr_Init();
}

void setUp(void)
{
  HeaterConfigMgr_Init();
}

void tearDown(void) {}

void test_get_returns_defaults_after_init(void)
{
  assert_active_is_default();
}

void test_set_valid_config_then_get_returns_it(void)
{
  HeaterConfig_T c = { 250, 300, 350, 500, 600U, 10000U };
  assert_accepted(&c);
}

void test_init_restores_defaults_after_set(void)
{
  HeaterConfig_T c = { 250, 300, 350, 500, 600U, 10000U };
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, HeaterConfigMgr_SetConfig(&c));
  HeaterConfigMgr_Init();
  assert_active_is_default();
}

void test_set_defaults_is_valid(void)
{
  HeaterConfig_T c = defaults();
  assert_accepted(&c);
}

void test_low_below_20_degc_rejected_20_accepted(void)
{
  HeaterConfig_T c = defaults();
  c.TargetTempLow = 199;
  assert_rejected(&c);
  c.TargetTempLow = 200;
  assert_accepted(&c);
}

void test_high_above_45_degc_rejected_45_accepted(void)
{
  HeaterConfig_T c = defaults();
  c.TargetTempHigh = 451;
  assert_rejected(&c);
  c.TargetTempHigh = 450;
  c.OverTempLimit  = 550;
  assert_accepted(&c);
}

void test_low_not_below_medium_rejected(void)
{
  HeaterConfig_T c = defaults();
  c.TargetTempLow = 350;  /* == medium */
  assert_rejected(&c);
  c.TargetTempLow = 360;  /* > medium */
  assert_rejected(&c);
  c.TargetTempLow = 349;
  assert_accepted(&c);
}

void test_medium_not_below_high_rejected(void)
{
  HeaterConfig_T c = defaults();
  c.TargetTempMedium = 400;  /* == high */
  assert_rejected(&c);
  c.TargetTempMedium = 410;  /* > high */
  assert_rejected(&c);
  c.TargetTempMedium = 399;
  assert_accepted(&c);
}

void test_overtemp_not_above_high_rejected(void)
{
  HeaterConfig_T c = defaults();
  c.OverTempLimit = 400;  /* == high */
  assert_rejected(&c);
  c.OverTempLimit = 399;
  assert_rejected(&c);
  c.OverTempLimit = 401;
  assert_accepted(&c);
}

void test_overtemp_above_70_degc_rejected_70_accepted(void)
{
  HeaterConfig_T c = defaults();
  c.OverTempLimit = 701;
  assert_rejected(&c);
  c.OverTempLimit = 700;
  assert_accepted(&c);
}

void test_max_high_level_time_boundaries(void)
{
  HeaterConfig_T c = defaults();
  c.MaxHighLevelTime = 59U;
  assert_rejected(&c);
  c.MaxHighLevelTime = 0U;
  assert_rejected(&c);
  c.MaxHighLevelTime = 7201U;
  assert_rejected(&c);
  c.MaxHighLevelTime = 60U;
  assert_accepted(&c);
  c.MaxHighLevelTime = 7200U;
  assert_accepted(&c);
}

void test_min_battery_voltage_boundaries(void)
{
  HeaterConfig_T c = defaults();
  c.MinBatteryVoltage = 8999U;
  assert_rejected(&c);
  c.MinBatteryVoltage = 13001U;
  assert_rejected(&c);
  c.MinBatteryVoltage = 9000U;
  assert_accepted(&c);
  c.MinBatteryVoltage = 13000U;
  assert_accepted(&c);
}

void test_rejected_set_keeps_previous_valid_custom_config(void)
{
  HeaterConfig_T good = { 250, 300, 350, 500, 600U, 10000U };
  HeaterConfig_T bad  = good;
  HeaterConfig_T got;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, HeaterConfigMgr_SetConfig(&good));
  bad.MaxHighLevelTime = 10U;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterConfig_I_E_INVALID_PARAM, HeaterConfigMgr_SetConfig(&bad));
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, HeaterConfigMgr_GetConfig(&got));
  assert_cfg_equal(&good, &got);
}

void test_multiple_violations_rejected(void)
{
  HeaterConfig_T c = { 100, 90, 80, 10, 1U, 100U };
  assert_rejected(&c);
}

void test_get_null_pointer_returns_not_ok(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterConfig_I_E_NOT_OK, HeaterConfigMgr_GetConfig(NULL_PTR));
}

void test_set_null_pointer_returns_not_ok_and_keeps_config(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterConfig_I_E_NOT_OK, HeaterConfigMgr_SetConfig(NULL_PTR));
  assert_active_is_default();
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_get_returns_defaults_after_init);
  RUN_TEST(test_set_valid_config_then_get_returns_it);
  RUN_TEST(test_init_restores_defaults_after_set);
  RUN_TEST(test_set_defaults_is_valid);
  RUN_TEST(test_low_below_20_degc_rejected_20_accepted);
  RUN_TEST(test_high_above_45_degc_rejected_45_accepted);
  RUN_TEST(test_low_not_below_medium_rejected);
  RUN_TEST(test_medium_not_below_high_rejected);
  RUN_TEST(test_overtemp_not_above_high_rejected);
  RUN_TEST(test_overtemp_above_70_degc_rejected_70_accepted);
  RUN_TEST(test_max_high_level_time_boundaries);
  RUN_TEST(test_min_battery_voltage_boundaries);
  RUN_TEST(test_rejected_set_keeps_previous_valid_custom_config);
  RUN_TEST(test_multiple_violations_rejected);
  RUN_TEST(test_get_null_pointer_returns_not_ok);
  RUN_TEST(test_set_null_pointer_returns_not_ok_and_keeps_config);
  return UNITY_END();
}
