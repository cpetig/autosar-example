#include "unity.h"
#include "Rte_SeatHeaterActuator.h"
#include "Rte_Stub_SeatHeaterActuator.h"

void setUp(void)
{
  RteStub_SeatHeaterActuator_Reset();
  SeatHeaterActuator_Init();
  RteStub_SeatHeaterActuator_ClearCaptures();
}

void tearDown(void) {}

static void activate(DutyCycle_T request)
{
  RteStub_Act.Duty_value = request;
  SeatHeaterActuator_OnDutyReceived();
}

void test_init_sets_pwm_to_zero(void)
{
  RteStub_SeatHeaterActuator_Reset();
  RteStub_Act.SetPwmDuty_last = 55U;
  SeatHeaterActuator_Init();
  TEST_ASSERT_EQUAL_UINT32(1U, RteStub_Act.SetPwmDuty_calls);
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
}

void test_soft_start_limits_increase_to_20_per_activation(void)
{
  static const DutyCycle_T expected[] = { 20U, 40U, 60U, 80U, 100U };
  unsigned i;
  for (i = 0U; i < 5U; i++)
  {
    activate(100U);
    TEST_ASSERT_EQUAL_UINT8(expected[i], RteStub_Act.SetPwmDuty_last);
  }
  activate(100U);
  TEST_ASSERT_EQUAL_UINT8(100U, RteStub_Act.SetPwmDuty_last);
  TEST_ASSERT_EQUAL_UINT32(6U, RteStub_Act.SetPwmDuty_calls);
}

void test_step_of_exactly_20_is_not_limited(void)
{
  activate(20U);
  TEST_ASSERT_EQUAL_UINT8(20U, RteStub_Act.SetPwmDuty_last);
}

void test_step_of_21_is_limited_to_20(void)
{
  activate(21U);
  TEST_ASSERT_EQUAL_UINT8(20U, RteStub_Act.SetPwmDuty_last);
  activate(21U);
  TEST_ASSERT_EQUAL_UINT8(21U, RteStub_Act.SetPwmDuty_last);
}

void test_decrease_is_immediate(void)
{
  unsigned i;
  for (i = 0U; i < 5U; i++) { activate(100U); }
  activate(30U);
  TEST_ASSERT_EQUAL_UINT8(30U, RteStub_Act.SetPwmDuty_last);
  activate(0U);
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
}

void test_same_value_repeated(void)
{
  activate(10U);
  activate(10U);
  TEST_ASSERT_EQUAL_UINT8(10U, RteStub_Act.SetPwmDuty_last);
}

void test_duty_above_100_is_replaced_by_zero(void)
{
  activate(60U);
  activate(60U);
  activate(60U);
  TEST_ASSERT_EQUAL_UINT8(60U, RteStub_Act.SetPwmDuty_last);
  activate(101U);
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
  activate(255U);
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
}

void test_duty_above_100_from_zero_gives_zero_not_soft_start(void)
{
  activate(200U);
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
}

void test_read_failure_gives_zero(void)
{
  activate(40U);
  activate(40U);
  TEST_ASSERT_EQUAL_UINT8(40U, RteStub_Act.SetPwmDuty_last);
  RteStub_Act.Duty_ret = RTE_E_NO_DATA;
  RteStub_Act.Duty_value = 80U;
  SeatHeaterActuator_OnDutyReceived();
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
}

void test_set_pwm_failure_keeps_soft_start_reference(void)
{
  RteStub_Act.SetPwmDuty_ret = RTE_E_IoHwAb_Pwm_I_E_NOT_OK;
  activate(100U);
  TEST_ASSERT_EQUAL_UINT8(20U, RteStub_Act.SetPwmDuty_last);
  /* hardware was not updated, so the next attempt still starts from 0 */
  RteStub_Act.SetPwmDuty_ret = RTE_E_OK;
  activate(100U);
  TEST_ASSERT_EQUAL_UINT8(20U, RteStub_Act.SetPwmDuty_last);
  activate(100U);
  TEST_ASSERT_EQUAL_UINT8(40U, RteStub_Act.SetPwmDuty_last);
}

void test_set_pwm_failure_on_decrease_keeps_previous_output_as_reference(void)
{
  unsigned i;
  for (i = 0U; i < 3U; i++) { activate(100U); }  /* output 60 */
  RteStub_Act.SetPwmDuty_ret = RTE_E_IoHwAb_Pwm_I_E_NOT_OK;
  activate(0U);
  TEST_ASSERT_EQUAL_UINT8(0U, RteStub_Act.SetPwmDuty_last);
  RteStub_Act.SetPwmDuty_ret = RTE_E_OK;
  activate(100U);
  TEST_ASSERT_EQUAL_UINT8(80U, RteStub_Act.SetPwmDuty_last);
}

static Std_ReturnType fail_above_30(DutyCycle_T d)
{
  return (d > 30U) ? RTE_E_IoHwAb_Pwm_I_E_NOT_OK : RTE_E_OK;
}

void test_set_pwm_callback_dynamic_failure(void)
{
  RteStub_Act.SetPwmDuty_cb = fail_above_30;
  activate(100U);  /* 20 ok */
  activate(100U);  /* 40 fails, output stays 20 */
  activate(100U);  /* 40 fails again */
  activate(25U);   /* ok */
  TEST_ASSERT_EQUAL_UINT8(4U, RteStub_Act.SetPwmDuty_hist_n);
  TEST_ASSERT_EQUAL_UINT8(20U, RteStub_Act.SetPwmDuty_hist[0]);
  TEST_ASSERT_EQUAL_UINT8(40U, RteStub_Act.SetPwmDuty_hist[1]);
  TEST_ASSERT_EQUAL_UINT8(40U, RteStub_Act.SetPwmDuty_hist[2]);
  TEST_ASSERT_EQUAL_UINT8(25U, RteStub_Act.SetPwmDuty_hist[3]);
}

void test_one_read_and_one_call_per_activation(void)
{
  activate(10U);
  TEST_ASSERT_EQUAL_UINT32(1U, RteStub_Act.Duty_calls);
  TEST_ASSERT_EQUAL_UINT32(1U, RteStub_Act.SetPwmDuty_calls);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_init_sets_pwm_to_zero);
  RUN_TEST(test_soft_start_limits_increase_to_20_per_activation);
  RUN_TEST(test_step_of_exactly_20_is_not_limited);
  RUN_TEST(test_step_of_21_is_limited_to_20);
  RUN_TEST(test_decrease_is_immediate);
  RUN_TEST(test_same_value_repeated);
  RUN_TEST(test_duty_above_100_is_replaced_by_zero);
  RUN_TEST(test_duty_above_100_from_zero_gives_zero_not_soft_start);
  RUN_TEST(test_read_failure_gives_zero);
  RUN_TEST(test_set_pwm_failure_keeps_soft_start_reference);
  RUN_TEST(test_set_pwm_failure_on_decrease_keeps_previous_output_as_reference);
  RUN_TEST(test_set_pwm_callback_dynamic_failure);
  RUN_TEST(test_one_read_and_one_call_per_activation);
  return UNITY_END();
}
