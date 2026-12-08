#include "unity.h"
#include "Rte_SeatTempSensor.h"
#include "Rte_Stub_SeatTempSensor.h"

void setUp(void)
{
  RteStub_SeatTempSensor_Reset();
  SeatTempSensor_Init();
  RteStub_SeatTempSensor_ClearCaptures();
}

void tearDown(void) {}

static void run_adc(AdcValue_T adc, unsigned n)
{
  unsigned i;
  RteStub_Sensor.ReadAdc_value = adc;
  for (i = 0U; i < n; i++)
  {
    SeatTempSensor_Run100ms();
  }
}

static void run_adc_error(unsigned n)
{
  unsigned i;
  RteStub_Sensor.ReadAdc_ret = RTE_E_IoHwAb_Adc_I_E_NOT_OK;
  for (i = 0U; i < n; i++)
  {
    SeatTempSensor_Run100ms();
  }
}

static void assert_out(Temperature_T value, SensorQualifier_T q)
{
  TEST_ASSERT_EQUAL_INT16(value, RteStub_Sensor.SeatTemp_last.Value);
  TEST_ASSERT_EQUAL_UINT8(q, RteStub_Sensor.SeatTemp_last.Qualifier);
}

void test_init_writes_zero_with_init_qualifier(void)
{
  RteStub_SeatTempSensor_Reset();
  RteStub_Sensor.SeatTemp_last.Value = 77;
  SeatTempSensor_Init();
  TEST_ASSERT_EQUAL_UINT32(1U, RteStub_Sensor.SeatTemp_calls);
  assert_out(0, QUALIFIER_INIT);
}

void test_writes_once_per_cycle(void)
{
  run_adc(2050U, 4U);
  TEST_ASSERT_EQUAL_UINT32(4U, RteStub_Sensor.SeatTemp_calls);
  TEST_ASSERT_EQUAL_UINT32(4U, RteStub_Sensor.ReadAdc_calls);
}

void test_adc_lower_end_maps_to_minus_40_degc(void)
{
  run_adc(50U, 1U);
  assert_out(-400, QUALIFIER_VALID);
}

void test_adc_upper_end_maps_to_150_degc(void)
{
  run_adc(4050U, 1U);
  assert_out(1500, QUALIFIER_VALID);
}

void test_adc_mid_value_exact(void)
{
  run_adc(2050U, 1U);
  assert_out(550, QUALIFIER_VALID);
}

void test_adc_1314_is_20_degc(void)
{
  run_adc(1314U, 1U);
  assert_out(200, QUALIFIER_VALID);
}

void test_short_circuit_only_after_three_samples_never_valid(void)
{
  run_adc(49U, 2U);
  assert_out(0, QUALIFIER_INIT);
  run_adc(49U, 1U);
  assert_out(0, QUALIFIER_SHORT_CIRCUIT);
}

void test_open_circuit_only_after_three_samples_never_valid(void)
{
  run_adc(4051U, 2U);
  assert_out(0, QUALIFIER_INIT);
  run_adc(4051U, 1U);
  assert_out(0, QUALIFIER_OPEN_CIRCUIT);
}

void test_short_circuit_after_valid_keeps_last_value_until_debounced(void)
{
  run_adc(2050U, 1U);
  run_adc(0U, 2U);
  assert_out(550, QUALIFIER_VALID);
  run_adc(0U, 1U);
  assert_out(550, QUALIFIER_SHORT_CIRCUIT);
}

void test_open_circuit_after_valid_keeps_last_value_until_debounced(void)
{
  run_adc(2050U, 1U);
  run_adc(4095U, 2U);
  assert_out(550, QUALIFIER_VALID);
  run_adc(4095U, 1U);
  assert_out(550, QUALIFIER_OPEN_CIRCUIT);
}

void test_value_retained_while_faulted(void)
{
  run_adc(2050U, 1U);
  run_adc(4095U, 20U);
  assert_out(550, QUALIFIER_OPEN_CIRCUIT);
}

void test_recovery_on_single_valid_sample(void)
{
  run_adc(2050U, 1U);
  run_adc(49U, 5U);
  assert_out(550, QUALIFIER_SHORT_CIRCUIT);
  run_adc(1314U, 1U);
  assert_out(200, QUALIFIER_VALID);
}

void test_valid_sample_resets_debounce(void)
{
  run_adc(2050U, 1U);
  run_adc(49U, 2U);
  run_adc(2050U, 1U);
  run_adc(49U, 2U);
  assert_out(550, QUALIFIER_VALID);
}

void test_read_adc_error_gives_comm_error_after_debounce(void)
{
  run_adc(2050U, 1U);
  run_adc_error(2U);
  assert_out(550, QUALIFIER_VALID);
  run_adc_error(1U);
  assert_out(550, QUALIFIER_COMM_ERROR);
}

void test_read_adc_error_never_valid_stays_init_then_comm_error(void)
{
  run_adc_error(2U);
  assert_out(0, QUALIFIER_INIT);
  run_adc_error(1U);
  assert_out(0, QUALIFIER_COMM_ERROR);
}

void test_read_adc_error_ignores_stale_adc_value(void)
{
  RteStub_Sensor.ReadAdc_value = 2050U;  /* would be valid, but call failed */
  run_adc_error(3U);
  assert_out(0, QUALIFIER_COMM_ERROR);
}

void test_comm_error_recovers_with_valid_sample(void)
{
  run_adc_error(5U);
  RteStub_Sensor.ReadAdc_ret = RTE_E_OK;
  run_adc(1314U, 1U);
  assert_out(200, QUALIFIER_VALID);
}

void test_adc_boundaries_49_and_4051_are_faults_50_and_4050_valid(void)
{
  run_adc(50U, 3U);
  assert_out(-400, QUALIFIER_VALID);
  run_adc(4050U, 3U);
  assert_out(1500, QUALIFIER_VALID);
  run_adc(49U, 3U);
  TEST_ASSERT_EQUAL_UINT8(QUALIFIER_SHORT_CIRCUIT, RteStub_Sensor.SeatTemp_last.Qualifier);
  run_adc(4050U, 1U);
  run_adc(4051U, 3U);
  TEST_ASSERT_EQUAL_UINT8(QUALIFIER_OPEN_CIRCUIT, RteStub_Sensor.SeatTemp_last.Qualifier);
}

void test_monotonic_and_in_range_over_full_valid_adc_range(void)
{
  AdcValue_T adc;
  Temperature_T prev = Temperature_T_LowerLimit;
  for (adc = 50U; adc <= 4050U; adc++)
  {
    run_adc(adc, 1U);
    TEST_ASSERT_EQUAL_UINT8(QUALIFIER_VALID, RteStub_Sensor.SeatTemp_last.Qualifier);
    TEST_ASSERT_TRUE(RteStub_Sensor.SeatTemp_last.Value >= prev);
    TEST_ASSERT_TRUE(RteStub_Sensor.SeatTemp_last.Value <= Temperature_T_UpperLimit);
    prev = RteStub_Sensor.SeatTemp_last.Value;
  }
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_init_writes_zero_with_init_qualifier);
  RUN_TEST(test_writes_once_per_cycle);
  RUN_TEST(test_adc_lower_end_maps_to_minus_40_degc);
  RUN_TEST(test_adc_upper_end_maps_to_150_degc);
  RUN_TEST(test_adc_mid_value_exact);
  RUN_TEST(test_adc_1314_is_20_degc);
  RUN_TEST(test_short_circuit_only_after_three_samples_never_valid);
  RUN_TEST(test_open_circuit_only_after_three_samples_never_valid);
  RUN_TEST(test_short_circuit_after_valid_keeps_last_value_until_debounced);
  RUN_TEST(test_open_circuit_after_valid_keeps_last_value_until_debounced);
  RUN_TEST(test_value_retained_while_faulted);
  RUN_TEST(test_recovery_on_single_valid_sample);
  RUN_TEST(test_valid_sample_resets_debounce);
  RUN_TEST(test_read_adc_error_gives_comm_error_after_debounce);
  RUN_TEST(test_read_adc_error_never_valid_stays_init_then_comm_error);
  RUN_TEST(test_read_adc_error_ignores_stale_adc_value);
  RUN_TEST(test_comm_error_recovers_with_valid_sample);
  RUN_TEST(test_adc_boundaries_49_and_4051_are_faults_50_and_4050_valid);
  RUN_TEST(test_monotonic_and_in_range_over_full_valid_adc_range);
  return UNITY_END();
}
