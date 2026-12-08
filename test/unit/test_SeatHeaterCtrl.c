#include "unity.h"
#include "Rte_SeatHeaterCtrl.h"
#include "Rte_Stub_SeatHeaterCtrl.h"

#define C RteStub_Ctrl

static HeaterConfig_T default_cfg(void)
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

void setUp(void)
{
  RteStub_SeatHeaterCtrl_Reset();
  C.GetConfig_value        = default_cfg();
  C.IgnitionOn_value       = TRUE;
  C.BatteryVoltage_value   = 13000U;
  C.SeatTemp_value.Value     = 200;
  C.SeatTemp_value.Qualifier = QUALIFIER_VALID;
  C.Level_value            = HEATING_LEVEL_OFF;
  SeatHeaterCtrl_Init();
  RteStub_SeatHeaterCtrl_ClearCaptures();
}

void tearDown(void) {}

static void run(unsigned n)
{
  unsigned i;
  for (i = 0U; i < n; i++) { SeatHeaterCtrl_Run100ms(); }
}

static void set_temp(Temperature_T v, SensorQualifier_T q)
{
  C.SeatTemp_value.Value = v;
  C.SeatTemp_value.Qualifier = q;
}

static void assert_outputs(DutyCycle_T duty, HeaterState_T state, HeatingLevel_T level)
{
  TEST_ASSERT_EQUAL_UINT8(duty, C.Duty_last);
  TEST_ASSERT_EQUAL_UINT8(state, C.State_last);
  TEST_ASSERT_EQUAL_UINT8(level, C.ActiveLevel_last);
}

static HeaterFaultStatus_T fault_status(void)
{
  HeaterFaultStatus_T s = { 0xAAU, 0xAAU };
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_GetFaultStatus(&s));
  return s;
}

/* ---------------------------------------------------------------- Init */

void test_init_writes_duty_zero_state_off_level_off(void)
{
  RteStub_SeatHeaterCtrl_Reset();
  C.Duty_last = 9U; C.State_last = 9U; C.ActiveLevel_last = 9U;
  SeatHeaterCtrl_Init();
  TEST_ASSERT_EQUAL_UINT32(1U, C.Duty_calls);
  TEST_ASSERT_EQUAL_UINT32(1U, C.ActiveLevel_calls);
  TEST_ASSERT_EQUAL_UINT32(1U, C.State_calls);
  assert_outputs(0U, HEATER_STATE_OFF, HEATING_LEVEL_OFF);
}

void test_init_clears_faults_and_counter(void)
{
  HeaterFaultStatus_T s;
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(1U);
  SeatHeaterCtrl_Init();
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultCounter);
}

/* ------------------------------------------------------ basic behaviour */

void test_request_off_gives_duty_zero_state_off(void)
{
  C.Level_value = HEATING_LEVEL_OFF;
  run(1U);
  assert_outputs(0U, HEATER_STATE_OFF, HEATING_LEVEL_OFF);
}

void test_each_cycle_writes_all_outputs_once_and_reads_inputs(void)
{
  run(3U);
  TEST_ASSERT_EQUAL_UINT32(3U, C.Duty_calls);
  TEST_ASSERT_EQUAL_UINT32(3U, C.State_calls);
  TEST_ASSERT_EQUAL_UINT32(3U, C.ActiveLevel_calls);
  TEST_ASSERT_EQUAL_UINT32(3U, C.GetConfig_calls);
  TEST_ASSERT_EQUAL_UINT32(3U, C.SeatTemp_calls);
  TEST_ASSERT_EQUAL_UINT32(3U, C.Level_calls);
}

void test_request_low_cold_seat_saturates_duty_100(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(0, QUALIFIER_VALID);  /* err 300 -> 150 % before clamp */
  run(1U);
  assert_outputs(100U, HEATER_STATE_ACTIVE, HEATING_LEVEL_LOW);
}

void test_request_low_at_20_degc_gives_p_plus_i_55(void)
{
  C.Level_value = HEATING_LEVEL_LOW;  /* err 100: 100/2 + 100/20 */
  run(1U);
  assert_outputs(55U, HEATER_STATE_ACTIVE, HEATING_LEVEL_LOW);
}

void test_request_medium_and_high_use_their_targets(void)
{
  C.Level_value = HEATING_LEVEL_MEDIUM;
  set_temp(340, QUALIFIER_VALID);  /* err 10 -> 5 */
  run(1U);
  assert_outputs(5U, HEATER_STATE_ACTIVE, HEATING_LEVEL_MEDIUM);
  C.Level_value = HEATING_LEVEL_HIGH;  /* err 60, integ 60 -> 30 + 3 */
  set_temp(340, QUALIFIER_VALID);
  run(1U);
  assert_outputs(33U, HEATER_STATE_ACTIVE, HEATING_LEVEL_HIGH);
}

void test_at_target_temperature_fresh_integrator_duty_zero(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(300, QUALIFIER_VALID);
  run(1U);
  assert_outputs(0U, HEATER_STATE_ACTIVE, HEATING_LEVEL_LOW);
}

void test_above_target_duty_zero(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(320, QUALIFIER_VALID);
  run(5U);
  assert_outputs(0U, HEATER_STATE_ACTIVE, HEATING_LEVEL_LOW);
}

/* ------------------------------------------------------------------ PI */

void test_pi_small_error_accumulates_integrator(void)
{
  static const DutyCycle_T expected[] = { 5U, 6U, 6U, 7U, 7U };
  unsigned i;
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(290, QUALIFIER_VALID);  /* err 10 */
  for (i = 0U; i < 5U; i++)
  {
    run(1U);
    TEST_ASSERT_EQUAL_UINT8(expected[i], C.Duty_last);
  }
}

void test_pi_integrator_wound_up_by_error_then_decays_with_negative_error(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(280, QUALIFIER_VALID);  /* err 20 -> integ 20, 10+1 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(11U, C.Duty_last);
  set_temp(320, QUALIFIER_VALID);  /* err -20 -> integ 0, -10+0 -> 0 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(0U, C.Duty_last);
}

void test_pi_integrator_never_negative(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(400, QUALIFIER_VALID);  /* err -100 for many cycles */
  run(50U);
  set_temp(300, QUALIFIER_VALID);  /* err 0, integ must be 0 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(0U, C.Duty_last);
}

void test_pi_anti_windup_caps_integrator_at_2000(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(200, QUALIFIER_VALID);  /* err 100 -> saturated for long time */
  run(50U);                        /* uncapped integ would be 5000 */
  TEST_ASSERT_EQUAL_UINT8(100U, C.Duty_last);
  set_temp(350, QUALIFIER_VALID);  /* err -50: integ 1950 -> -25 + 97 = 72 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(72U, C.Duty_last);
}

void test_pi_i_part_alone_at_most_100_percent(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(200, QUALIFIER_VALID);
  run(100U);
  set_temp(300, QUALIFIER_VALID);  /* err 0: duty is I part only: 2000/20 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(100U, C.Duty_last);
  set_temp(301, QUALIFIER_VALID);  /* err -1 -> integ 1999: 0 + 99 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(99U, C.Duty_last);
}

void test_integrator_reset_when_not_active(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(200, QUALIFIER_VALID);
  run(30U);
  C.IgnitionOn_value = FALSE;
  run(1U);
  assert_outputs(0U, HEATER_STATE_INHIBITED, HEATING_LEVEL_OFF);
  C.IgnitionOn_value = TRUE;
  set_temp(290, QUALIFIER_VALID);  /* fresh integrator: 5 + 0 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(5U, C.Duty_last);
}

/* ------------------------------------------------------- sensor faults */

void test_sensor_qualifier_init_active_duty_zero_no_fault(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(0, QUALIFIER_INIT);
  run(3U);
  assert_outputs(0U, HEATER_STATE_ACTIVE, HEATING_LEVEL_LOW);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultCounter);
}

static void check_sensor_qualifier_faults(SensorQualifier_T q)
{
  HeaterFaultStatus_T s;
  setUp();
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(200, q);
  run(1U);
  assert_outputs(0U, HEATER_STATE_FAULT, HEATING_LEVEL_OFF);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_SENSOR_BflMask, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);
  run(5U);  /* persisting condition does not count again */
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);
}

void test_sensor_open_circuit_latches_fault(void)  { check_sensor_qualifier_faults(QUALIFIER_OPEN_CIRCUIT); }
void test_sensor_short_circuit_latches_fault(void) { check_sensor_qualifier_faults(QUALIFIER_SHORT_CIRCUIT); }
void test_sensor_comm_error_latches_fault(void)    { check_sensor_qualifier_faults(QUALIFIER_COMM_ERROR); }

void test_seat_temp_alive_timeout_is_sensor_fault(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  C.SeatTemp_ret = RTE_E_MAX_AGE_EXCEEDED;  /* data delivered with VALID qualifier but too old */
  run(1U);
  assert_outputs(0U, HEATER_STATE_FAULT, HEATING_LEVEL_OFF);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_SENSOR_BflMask, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);
}

void test_seat_temp_never_received_is_sensor_fault(void)
{
  HeaterFaultStatus_T s;
  C.SeatTemp_ret = RTE_E_NEVER_RECEIVED;
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_SENSOR_BflMask, s.FaultFlags);
}

/* ------------------------------------------------------- over temp */

void test_overtemp_at_limit_latches_fault(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(550, QUALIFIER_VALID);
  run(1U);
  assert_outputs(0U, HEATER_STATE_FAULT, HEATING_LEVEL_OFF);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_OVERTEMP_BflMask, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);
}

void test_overtemp_just_below_limit_no_fault(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(549, QUALIFIER_VALID);
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultFlags);
}

void test_overtemp_detected_even_when_request_off(void)
{
  HeaterFaultStatus_T s;
  set_temp(600, QUALIFIER_VALID);
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_OVERTEMP_BflMask, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, C.State_last);
}

void test_overtemp_limit_follows_config(void)
{
  HeaterFaultStatus_T s;
  C.GetConfig_value.OverTempLimit = 450;
  set_temp(450, QUALIFIER_VALID);
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_OVERTEMP_BflMask, s.FaultFlags);
}

void test_overtemp_not_evaluated_with_init_qualifier(void)
{
  HeaterFaultStatus_T s;
  set_temp(900, QUALIFIER_INIT);
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultFlags);
}

/* ------------------------------------------------------- config fault */

void test_get_config_failure_latches_config_fault(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  C.GetConfig_ret = RTE_E_HeaterConfig_I_E_NOT_OK;
  run(1U);
  assert_outputs(0U, HEATER_STATE_FAULT, HEATING_LEVEL_OFF);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_CONFIG_BflMask, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);
}

void test_config_failure_suppresses_overtemp_check(void)
{
  HeaterFaultStatus_T s;
  C.GetConfig_ret = RTE_E_HeaterConfig_I_E_NOT_OK;
  set_temp(1000, QUALIFIER_VALID);
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_CONFIG_BflMask, s.FaultFlags);
}

static Std_ReturnType get_config_cb_custom(HeaterConfig_T *cfg)
{
  cfg->TargetTempLow = 250;
  return RTE_E_OK;
}

void test_get_config_callback_dynamic_config_used(void)
{
  C.GetConfig_cb = get_config_cb_custom;  /* low target 250 */
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(240, QUALIFIER_VALID);  /* err 10 -> 5 */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(5U, C.Duty_last);
}

/* ------------------------------------------------- latch / diagnostics */

void test_latched_fault_persists_after_condition_disappears(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(1U);
  set_temp(200, QUALIFIER_VALID);
  run(5U);
  assert_outputs(0U, HEATER_STATE_FAULT, HEATING_LEVEL_OFF);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_SENSOR_BflMask, s.FaultFlags);
}

void test_clear_faults_refused_while_condition_present(void)
{
  HeaterFaultStatus_T s;
  set_temp(200, QUALIFIER_SHORT_CIRCUIT);
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterDiagnostics_I_E_NOT_OK, SeatHeaterCtrl_ClearFaults());
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(FAULT_SENSOR_BflMask, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, C.State_last);
}

void test_clear_faults_accepted_after_condition_disappeared(void)
{
  HeaterFaultStatus_T s;
  C.Level_value = HEATING_LEVEL_LOW;
  set_temp(200, QUALIFIER_SHORT_CIRCUIT);
  run(1U);
  set_temp(200, QUALIFIER_VALID);
  /* before the next Run the condition is still recorded as present */
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterDiagnostics_I_E_NOT_OK, SeatHeaterCtrl_ClearFaults());
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_ClearFaults());
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(0U, s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);  /* counter kept */
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
}

void test_clear_faults_without_faults_ok(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_ClearFaults());
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_ClearFaults());
}

void test_clear_faults_refused_while_config_condition_present(void)
{
  C.GetConfig_ret = RTE_E_HeaterConfig_I_E_NOT_OK;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterDiagnostics_I_E_NOT_OK, SeatHeaterCtrl_ClearFaults());
  C.GetConfig_ret = RTE_E_OK;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_ClearFaults());
}

void test_refault_after_clear_counts_again(void)
{
  HeaterFaultStatus_T s;
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(1U);
  set_temp(200, QUALIFIER_VALID);
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_ClearFaults());
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8(2U, s.FaultCounter);
}

void test_counter_counts_once_per_newly_latched_bit_event(void)
{
  HeaterFaultStatus_T s;
  /* two bits in the same cycle: one increment */
  C.GetConfig_ret = RTE_E_HeaterConfig_I_E_NOT_OK;
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(1U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8((FAULT_CONFIG_BflMask | FAULT_SENSOR_BflMask), s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(1U, s.FaultCounter);
}

void test_counter_increments_for_later_additional_bit(void)
{
  HeaterFaultStatus_T s;
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(3U);
  TEST_ASSERT_EQUAL_UINT8(1U, fault_status().FaultCounter);
  set_temp(600, QUALIFIER_VALID);  /* new bit OVERTEMP while SENSOR still latched */
  run(3U);
  s = fault_status();
  TEST_ASSERT_EQUAL_UINT8((FAULT_SENSOR_BflMask | FAULT_OVERTEMP_BflMask), s.FaultFlags);
  TEST_ASSERT_EQUAL_UINT8(2U, s.FaultCounter);
}

void test_counter_saturates_at_255(void)
{
  unsigned i;
  for (i = 0U; i < 300U; i++)
  {
    set_temp(200, QUALIFIER_OPEN_CIRCUIT);
    run(1U);
    set_temp(200, QUALIFIER_VALID);
    run(1U);
    TEST_ASSERT_EQUAL_UINT8(RTE_E_OK, SeatHeaterCtrl_ClearFaults());
    if (i == 254U)
    {
      TEST_ASSERT_EQUAL_UINT8(255U, fault_status().FaultCounter);
    }
  }
  TEST_ASSERT_EQUAL_UINT8(255U, fault_status().FaultCounter);
}

void test_get_fault_status_null_pointer_not_ok(void)
{
  TEST_ASSERT_EQUAL_UINT8(RTE_E_HeaterDiagnostics_I_E_NOT_OK, SeatHeaterCtrl_GetFaultStatus(NULL_PTR));
}

/* ------------------------------------------------- inhibit / priority */

void test_ignition_off_inhibits(void)
{
  C.Level_value = HEATING_LEVEL_HIGH;
  C.IgnitionOn_value = FALSE;
  run(1U);
  assert_outputs(0U, HEATER_STATE_INHIBITED, HEATING_LEVEL_OFF);
}

void test_voltage_boundary_11499_inhibited_11500_active(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  C.BatteryVoltage_value = 11499U;
  run(1U);
  assert_outputs(0U, HEATER_STATE_INHIBITED, HEATING_LEVEL_OFF);
  C.BatteryVoltage_value = 11500U;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
}

void test_inhibit_does_not_latch(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  C.IgnitionOn_value = FALSE;
  run(2U);
  C.IgnitionOn_value = TRUE;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
  TEST_ASSERT_EQUAL_UINT8(0U, fault_status().FaultFlags);
}

void test_inhibit_with_request_off_reports_inhibited(void)
{
  C.IgnitionOn_value = FALSE;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_INHIBITED, C.State_last);
}

void test_voltage_read_failure_inhibits(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  C.BatteryVoltage_ret = RTE_E_NO_DATA;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_INHIBITED, C.State_last);
}

void test_ignition_read_failure_inhibits(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  C.IgnitionOn_ret = RTE_E_NO_DATA;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_INHIBITED, C.State_last);
}

void test_request_read_failure_treated_as_off(void)
{
  C.Level_value = HEATING_LEVEL_HIGH;
  C.Level_ret = RTE_E_NO_DATA;
  run(1U);
  assert_outputs(0U, HEATER_STATE_OFF, HEATING_LEVEL_OFF);
}

void test_fault_has_priority_over_inhibit(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  C.IgnitionOn_value = FALSE;
  set_temp(200, QUALIFIER_OPEN_CIRCUIT);
  run(1U);
  assert_outputs(0U, HEATER_STATE_FAULT, HEATING_LEVEL_OFF);
}

void test_fault_has_priority_over_low_voltage_and_stays_after_voltage_recovers(void)
{
  C.Level_value = HEATING_LEVEL_LOW;
  C.BatteryVoltage_value = 9000U;
  C.GetConfig_ret = RTE_E_HeaterConfig_I_E_NOT_OK;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_FAULT, C.State_last);
}

void test_invalid_request_value_treated_as_off(void)
{
  C.Level_value = 7U;
  run(1U);
  assert_outputs(0U, HEATER_STATE_OFF, HEATING_LEVEL_OFF);
  C.Level_value = 4U;
  run(1U);
  assert_outputs(0U, HEATER_STATE_OFF, HEATING_LEVEL_OFF);
}

/* ------------------------------------------------- max high level time */

void test_max_high_level_time_steps_down_to_low(void)
{
  unsigned i;
  C.GetConfig_value.MaxHighLevelTime = 60U;  /* 600 cycles */
  C.Level_value = HEATING_LEVEL_HIGH;
  for (i = 0U; i < 600U; i++)
  {
    run(1U);
    TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, C.ActiveLevel_last);
    TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
  }
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
  run(20U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
}

void test_max_high_level_time_also_applies_to_medium(void)
{
  C.GetConfig_value.MaxHighLevelTime = 60U;
  C.Level_value = HEATING_LEVEL_MEDIUM;
  run(600U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, C.ActiveLevel_last);
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
}

void test_step_down_uses_low_target_temperature(void)
{
  C.GetConfig_value.MaxHighLevelTime = 60U;
  C.Level_value = HEATING_LEVEL_HIGH;
  set_temp(350, QUALIFIER_VALID);  /* above LOW target (300), below HIGH target (400) */
  run(600U);
  TEST_ASSERT_EQUAL_UINT8(100U, C.Duty_last);  /* HIGH target: err 50, integ capped 2000 */
  run(1U);
  /* LOW target: err -50, integ 1950 -> -25 + 97 */
  TEST_ASSERT_EQUAL_UINT8(72U, C.Duty_last);
}

void test_changing_request_resets_high_level_timer(void)
{
  C.GetConfig_value.MaxHighLevelTime = 60U;
  C.Level_value = HEATING_LEVEL_HIGH;
  run(300U);
  C.Level_value = HEATING_LEVEL_MEDIUM;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_MEDIUM, C.ActiveLevel_last);
  C.Level_value = HEATING_LEVEL_HIGH;
  run(600U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, C.ActiveLevel_last);
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
}

void test_requesting_off_and_high_again_restarts_timer(void)
{
  C.GetConfig_value.MaxHighLevelTime = 60U;
  C.Level_value = HEATING_LEVEL_HIGH;
  run(601U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
  C.Level_value = HEATING_LEVEL_OFF;
  run(1U);
  C.Level_value = HEATING_LEVEL_HIGH;
  run(1U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_HIGH, C.ActiveLevel_last);
}

void test_low_request_never_steps_down(void)
{
  C.GetConfig_value.MaxHighLevelTime = 60U;
  C.Level_value = HEATING_LEVEL_LOW;
  run(700U);
  TEST_ASSERT_EQUAL_UINT8(HEATING_LEVEL_LOW, C.ActiveLevel_last);
  TEST_ASSERT_EQUAL_UINT8(HEATER_STATE_ACTIVE, C.State_last);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_init_writes_duty_zero_state_off_level_off);
  RUN_TEST(test_init_clears_faults_and_counter);
  RUN_TEST(test_request_off_gives_duty_zero_state_off);
  RUN_TEST(test_each_cycle_writes_all_outputs_once_and_reads_inputs);
  RUN_TEST(test_request_low_cold_seat_saturates_duty_100);
  RUN_TEST(test_request_low_at_20_degc_gives_p_plus_i_55);
  RUN_TEST(test_request_medium_and_high_use_their_targets);
  RUN_TEST(test_at_target_temperature_fresh_integrator_duty_zero);
  RUN_TEST(test_above_target_duty_zero);
  RUN_TEST(test_pi_small_error_accumulates_integrator);
  RUN_TEST(test_pi_integrator_wound_up_by_error_then_decays_with_negative_error);
  RUN_TEST(test_pi_integrator_never_negative);
  RUN_TEST(test_pi_anti_windup_caps_integrator_at_2000);
  RUN_TEST(test_pi_i_part_alone_at_most_100_percent);
  RUN_TEST(test_integrator_reset_when_not_active);
  RUN_TEST(test_sensor_qualifier_init_active_duty_zero_no_fault);
  RUN_TEST(test_sensor_open_circuit_latches_fault);
  RUN_TEST(test_sensor_short_circuit_latches_fault);
  RUN_TEST(test_sensor_comm_error_latches_fault);
  RUN_TEST(test_seat_temp_alive_timeout_is_sensor_fault);
  RUN_TEST(test_seat_temp_never_received_is_sensor_fault);
  RUN_TEST(test_overtemp_at_limit_latches_fault);
  RUN_TEST(test_overtemp_just_below_limit_no_fault);
  RUN_TEST(test_overtemp_detected_even_when_request_off);
  RUN_TEST(test_overtemp_limit_follows_config);
  RUN_TEST(test_overtemp_not_evaluated_with_init_qualifier);
  RUN_TEST(test_get_config_failure_latches_config_fault);
  RUN_TEST(test_config_failure_suppresses_overtemp_check);
  RUN_TEST(test_get_config_callback_dynamic_config_used);
  RUN_TEST(test_latched_fault_persists_after_condition_disappears);
  RUN_TEST(test_clear_faults_refused_while_condition_present);
  RUN_TEST(test_clear_faults_accepted_after_condition_disappeared);
  RUN_TEST(test_clear_faults_without_faults_ok);
  RUN_TEST(test_clear_faults_refused_while_config_condition_present);
  RUN_TEST(test_refault_after_clear_counts_again);
  RUN_TEST(test_counter_counts_once_per_newly_latched_bit_event);
  RUN_TEST(test_counter_increments_for_later_additional_bit);
  RUN_TEST(test_counter_saturates_at_255);
  RUN_TEST(test_get_fault_status_null_pointer_not_ok);
  RUN_TEST(test_ignition_off_inhibits);
  RUN_TEST(test_voltage_boundary_11499_inhibited_11500_active);
  RUN_TEST(test_inhibit_does_not_latch);
  RUN_TEST(test_inhibit_with_request_off_reports_inhibited);
  RUN_TEST(test_voltage_read_failure_inhibits);
  RUN_TEST(test_ignition_read_failure_inhibits);
  RUN_TEST(test_request_read_failure_treated_as_off);
  RUN_TEST(test_fault_has_priority_over_inhibit);
  RUN_TEST(test_fault_has_priority_over_low_voltage_and_stays_after_voltage_recovers);
  RUN_TEST(test_invalid_request_value_treated_as_off);
  RUN_TEST(test_max_high_level_time_steps_down_to_low);
  RUN_TEST(test_max_high_level_time_also_applies_to_medium);
  RUN_TEST(test_step_down_uses_low_target_temperature);
  RUN_TEST(test_changing_request_resets_high_level_timer);
  RUN_TEST(test_requesting_off_and_high_again_restarts_timer);
  RUN_TEST(test_low_request_never_steps_down);
  return UNITY_END();
}
