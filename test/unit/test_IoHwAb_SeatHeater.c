#include "unity.h"
#include "Rte_IoHwAb_SeatHeater.h"
#include "IoHwAb_SeatHeater_Sim.h"

void setUp(void)
{
  IoHwAbSim_Reset();
}

void tearDown(void) {}

void test_read_adc_returns_default_sim_value(void)
{
  AdcValue_T v = 0U;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadAdc(&v));
  TEST_ASSERT_EQUAL_UINT16(1314U, v);
}

void test_read_adc_returns_sim_value(void)
{
  AdcValue_T v = 0U;
  IoHwAbSim_SetAdc(4095U, TRUE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadAdc(&v));
  TEST_ASSERT_EQUAL_UINT16(4095U, v);
}

void test_read_adc_unhealthy_returns_error_and_keeps_output(void)
{
  AdcValue_T v = 1234U;
  IoHwAbSim_SetAdc(500U, FALSE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_IoHwAb_Adc_I_E_NOT_OK, IoHwAb_SeatHeater_ReadAdc(&v));
  TEST_ASSERT_EQUAL_UINT16(1234U, v);
}

void test_read_adc_recovers_when_healthy_again(void)
{
  AdcValue_T v = 0U;
  IoHwAbSim_SetAdc(500U, FALSE);
  IoHwAbSim_SetAdc(600U, TRUE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadAdc(&v));
  TEST_ASSERT_EQUAL_UINT16(600U, v);
}

void test_read_adc_null_pointer_returns_error(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_IoHwAb_Adc_I_E_NOT_OK, IoHwAb_SeatHeater_ReadAdc(NULL_PTR));
}

void test_set_pwm_duty_stores_value(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_SetPwmDuty(42U));
  TEST_ASSERT_EQUAL_UINT8(42U, IoHwAbSim_GetPwm());
}

void test_set_pwm_duty_accepts_0_and_100(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_SetPwmDuty(100U));
  TEST_ASSERT_EQUAL_UINT8(100U, IoHwAbSim_GetPwm());
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_SetPwmDuty(0U));
  TEST_ASSERT_EQUAL_UINT8(0U, IoHwAbSim_GetPwm());
}

void test_set_pwm_duty_above_100_rejected_and_not_stored(void)
{
  IoHwAb_SeatHeater_SetPwmDuty(30U);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_IoHwAb_Pwm_I_E_NOT_OK, IoHwAb_SeatHeater_SetPwmDuty(101U));
  TEST_ASSERT_EQUAL_UINT8(RTE_E_IoHwAb_Pwm_I_E_NOT_OK, IoHwAb_SeatHeater_SetPwmDuty(255U));
  TEST_ASSERT_EQUAL_UINT8(30U, IoHwAbSim_GetPwm());
}

void test_set_pwm_duty_unhealthy_rejected_and_not_stored(void)
{
  IoHwAb_SeatHeater_SetPwmDuty(30U);
  IoHwAbSim_SetPwmHealthy(FALSE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_IoHwAb_Pwm_I_E_NOT_OK, IoHwAb_SeatHeater_SetPwmDuty(50U));
  TEST_ASSERT_EQUAL_UINT8(30U, IoHwAbSim_GetPwm());
  IoHwAbSim_SetPwmHealthy(TRUE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_SetPwmDuty(50U));
  TEST_ASSERT_EQUAL_UINT8(50U, IoHwAbSim_GetPwm());
}

void test_read_dio_follows_button(void)
{
  boolean level = TRUE;
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadDio(&level));
  TEST_ASSERT_EQUAL_UINT8(FALSE, level);
  IoHwAbSim_SetButton(TRUE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadDio(&level));
  TEST_ASSERT_EQUAL_UINT8(TRUE, level);
  IoHwAbSim_SetButton(FALSE);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadDio(&level));
  TEST_ASSERT_EQUAL_UINT8(FALSE, level);
}

void test_read_dio_null_pointer_returns_error(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_IoHwAb_Dio_I_E_NOT_OK, IoHwAb_SeatHeater_ReadDio(NULL_PTR));
}

void test_sim_reset_restores_defaults(void)
{
  AdcValue_T v = 0U;
  boolean level = TRUE;
  IoHwAbSim_SetAdc(10U, FALSE);
  IoHwAbSim_SetButton(TRUE);
  IoHwAbSim_SetPwmHealthy(FALSE);
  IoHwAbSim_Reset();
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadAdc(&v));
  TEST_ASSERT_EQUAL_UINT16(1314U, v);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_ReadDio(&level));
  TEST_ASSERT_EQUAL_UINT8(FALSE, level);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, IoHwAb_SeatHeater_SetPwmDuty(1U));
  TEST_ASSERT_EQUAL_UINT8(1U, IoHwAbSim_GetPwm());
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_read_adc_returns_default_sim_value);
  RUN_TEST(test_read_adc_returns_sim_value);
  RUN_TEST(test_read_adc_unhealthy_returns_error_and_keeps_output);
  RUN_TEST(test_read_adc_recovers_when_healthy_again);
  RUN_TEST(test_read_adc_null_pointer_returns_error);
  RUN_TEST(test_set_pwm_duty_stores_value);
  RUN_TEST(test_set_pwm_duty_accepts_0_and_100);
  RUN_TEST(test_set_pwm_duty_above_100_rejected_and_not_stored);
  RUN_TEST(test_set_pwm_duty_unhealthy_rejected_and_not_stored);
  RUN_TEST(test_read_dio_follows_button);
  RUN_TEST(test_read_dio_null_pointer_returns_error);
  RUN_TEST(test_sim_reset_restores_defaults);
  return UNITY_END();
}
