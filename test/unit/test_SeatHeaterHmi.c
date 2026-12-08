#include "unity.h"
#include "Rte_SeatHeaterHmi.h"
#include "Rte_Stub_SeatHeaterHmi.h"

void setUp(void)
{
  RteStub_SeatHeaterHmi_Reset();
  SeatHeaterHmi_Init();
  RteStub_SeatHeaterHmi_ClearCaptures();
}

void tearDown(void) {}

/** Run n 10 ms cycles with the given raw button level. */
static void cycles(boolean pressed, unsigned n)
{
  unsigned i;
  RteStub_Hmi.ReadDio_value = pressed;
  for (i = 0U; i < n; i++)
  {
    SeatHeaterHmi_Run10ms();
  }
}

/** Debounced full press (3 cycles pressed) followed by full release (3 cycles). */
static void press_and_release(void)
{
  cycles(TRUE, 3U);
  cycles(FALSE, 3U);
}

void test_init_writes_off(void)
{
  RteStub_SeatHeaterHmi_Reset();
  RteStub_Hmi.Level_last = 99U;
  SeatHeaterHmi_Init();
  TEST_ASSERT_EQUAL_UINT32(1U, RteStub_Hmi.Level_calls);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
}

void test_no_press_writes_off_each_cycle(void)
{
  unsigned i;
  cycles(FALSE, 5U);
  TEST_ASSERT_EQUAL_UINT32(5U, RteStub_Hmi.Level_calls);
  TEST_ASSERT_EQUAL_UINT32(5U, RteStub_Hmi.ReadDio_calls);
  for (i = 0U; i < 5U; i++)
  {
    TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_hist[i]);
  }
}

void test_press_shorter_than_debounce_ignored(void)
{
  cycles(TRUE, 2U);
  cycles(FALSE, 5U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
  cycles(TRUE, 2U);
  cycles(FALSE, 1U);
  cycles(TRUE, 2U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
}

void test_press_accepted_on_third_cycle(void)
{
  cycles(TRUE, 2U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
  cycles(TRUE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
}

void test_press_held_gives_low_once(void)
{
  unsigned i;
  cycles(TRUE, 50U);
  for (i = 0U; i < RteStub_Hmi.Level_hist_n; i++)
  {
    TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_hist[i]);
  }
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
}

void test_short_release_glitch_does_not_retrigger(void)
{
  cycles(TRUE, 3U);
  cycles(FALSE, 2U);
  cycles(TRUE, 5U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
}

void test_release_and_press_cycles_levels_with_wraparound(void)
{
  press_and_release();
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
  press_and_release();
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, RteStub_Hmi.Level_last);
  press_and_release();
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, RteStub_Hmi.Level_last);
  press_and_release();
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
  press_and_release();
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
}

void test_read_dio_error_treated_as_not_pressed(void)
{
  RteStub_Hmi.ReadDio_ret = RTE_E_IoHwAb_Dio_I_E_NOT_OK;
  cycles(TRUE, 10U);  /* value says pressed, but the call failed */
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
}

void test_read_dio_error_during_press_aborts_debounce(void)
{
  cycles(TRUE, 2U);
  RteStub_Hmi.ReadDio_ret = RTE_E_IoHwAb_Dio_I_E_NOT_OK;
  cycles(TRUE, 1U);
  RteStub_Hmi.ReadDio_ret = RTE_E_OK;
  cycles(TRUE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
}

void test_nonzero_raw_level_counts_as_pressed(void)
{
  cycles(2U, 3U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
}

static Std_ReturnType readdio_cb_pressed(boolean *Level)
{
  *Level = TRUE;
  return RTE_E_OK;
}

void test_read_dio_callback_overrides_value(void)
{
  RteStub_Hmi.ReadDio_value = FALSE;
  RteStub_Hmi.ReadDio_cb = readdio_cb_pressed;
  SeatHeaterHmi_Run10ms();
  SeatHeaterHmi_Run10ms();
  SeatHeaterHmi_Run10ms();
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
  TEST_ASSERT_FALSE(RteStub_Hmi.ReadDio_arg_was_null);
}

static void to_level(unsigned n)
{
  unsigned i;
  for (i = 0U; i < n; i++)
  {
    press_and_release();
  }
}

void test_status_fault_resets_level_to_off(void)
{
  to_level(2U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, RteStub_Hmi.Level_last);
  RteStub_Hmi.State_value = HEATER_STATE_FAULT;
  cycles(FALSE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
  /* next press starts at LOW again */
  RteStub_Hmi.State_value = HEATER_STATE_OFF;
  to_level(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, RteStub_Hmi.Level_last);
}

void test_status_inhibited_resets_level_to_off(void)
{
  to_level(3U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, RteStub_Hmi.Level_last);
  RteStub_Hmi.State_value = HEATER_STATE_INHIBITED;
  cycles(FALSE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_OFF, RteStub_Hmi.Level_last);
}

void test_status_active_or_off_does_not_reset(void)
{
  to_level(2U);
  RteStub_Hmi.State_value = HEATER_STATE_ACTIVE;
  cycles(FALSE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, RteStub_Hmi.Level_last);
  RteStub_Hmi.State_value = HEATER_STATE_OFF;
  cycles(FALSE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, RteStub_Hmi.Level_last);
}

void test_status_read_failure_does_not_reset(void)
{
  to_level(2U);
  RteStub_Hmi.State_value = HEATER_STATE_FAULT;
  RteStub_Hmi.State_ret = RTE_E_NEVER_RECEIVED;
  cycles(FALSE, 1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, RteStub_Hmi.Level_last);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_init_writes_off);
  RUN_TEST(test_no_press_writes_off_each_cycle);
  RUN_TEST(test_press_shorter_than_debounce_ignored);
  RUN_TEST(test_press_accepted_on_third_cycle);
  RUN_TEST(test_press_held_gives_low_once);
  RUN_TEST(test_short_release_glitch_does_not_retrigger);
  RUN_TEST(test_release_and_press_cycles_levels_with_wraparound);
  RUN_TEST(test_read_dio_error_treated_as_not_pressed);
  RUN_TEST(test_read_dio_error_during_press_aborts_debounce);
  RUN_TEST(test_nonzero_raw_level_counts_as_pressed);
  RUN_TEST(test_read_dio_callback_overrides_value);
  RUN_TEST(test_status_fault_resets_level_to_off);
  RUN_TEST(test_status_inhibited_resets_level_to_off);
  RUN_TEST(test_status_active_or_off_does_not_reset);
  RUN_TEST(test_status_read_failure_does_not_reset);
  return UNITY_END();
}
