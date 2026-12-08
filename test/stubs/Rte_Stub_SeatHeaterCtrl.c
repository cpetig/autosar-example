#include <string.h>
#include "Rte_Stub_SeatHeaterCtrl.h"
#include "Rte_SeatHeaterCtrl.h"

RteStub_Ctrl_T RteStub_Ctrl;

void RteStub_SeatHeaterCtrl_ClearCaptures(void)
{
  RteStub_Ctrl.Level_calls          = 0U;
  RteStub_Ctrl.SeatTemp_calls       = 0U;
  RteStub_Ctrl.BatteryVoltage_calls = 0U;
  RteStub_Ctrl.IgnitionOn_calls     = 0U;
  RteStub_Ctrl.GetConfig_calls      = 0U;

  RteStub_Ctrl.Duty_calls = 0U;
  RteStub_Ctrl.Duty_last = 0U;
  memset(RteStub_Ctrl.Duty_hist, 0, sizeof(RteStub_Ctrl.Duty_hist));
  RteStub_Ctrl.Duty_hist_n = 0U;

  RteStub_Ctrl.ActiveLevel_calls = 0U;
  RteStub_Ctrl.ActiveLevel_last = 0U;
  memset(RteStub_Ctrl.ActiveLevel_hist, 0, sizeof(RteStub_Ctrl.ActiveLevel_hist));
  RteStub_Ctrl.ActiveLevel_hist_n = 0U;

  RteStub_Ctrl.State_calls = 0U;
  RteStub_Ctrl.State_last = 0U;
  memset(RteStub_Ctrl.State_hist, 0, sizeof(RteStub_Ctrl.State_hist));
  RteStub_Ctrl.State_hist_n = 0U;
}

void RteStub_SeatHeaterCtrl_Reset(void)
{
  memset(&RteStub_Ctrl, 0, sizeof(RteStub_Ctrl));
  RteStub_Ctrl.Level_ret              = RTE_E_OK;
  RteStub_Ctrl.SeatTemp_ret           = RTE_E_OK;
  RteStub_Ctrl.BatteryVoltage_ret     = RTE_E_OK;
  RteStub_Ctrl.IgnitionOn_ret         = RTE_E_OK;
  RteStub_Ctrl.Duty_ret               = RTE_E_OK;
  RteStub_Ctrl.ActiveLevel_ret        = RTE_E_OK;
  RteStub_Ctrl.State_ret              = RTE_E_OK;
  RteStub_Ctrl.GetConfig_ret          = RTE_E_OK;
  RteStub_Ctrl.Level_value            = HEATING_LEVEL_OFF;
  RteStub_Ctrl.SeatTemp_value.Value   = 0;
  RteStub_Ctrl.SeatTemp_value.Qualifier = QUALIFIER_VALID;
  RteStub_Ctrl.IgnitionOn_value       = FALSE;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_HeatingRequest_Level(HeatingLevel_T *data)
{
  RteStub_Ctrl.Level_calls++;
  if (data != NULL_PTR) { *data = RteStub_Ctrl.Level_value; }
  return RteStub_Ctrl.Level_ret;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_SeatTemperature_SeatTemp(SeatTemperature_T *data)
{
  RteStub_Ctrl.SeatTemp_calls++;
  if (data != NULL_PTR) { *data = RteStub_Ctrl.SeatTemp_value; }
  return RteStub_Ctrl.SeatTemp_ret;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_VehicleState_BatteryVoltage(Voltage_T *data)
{
  RteStub_Ctrl.BatteryVoltage_calls++;
  if (data != NULL_PTR) { *data = RteStub_Ctrl.BatteryVoltage_value; }
  return RteStub_Ctrl.BatteryVoltage_ret;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_VehicleState_IgnitionOn(boolean *data)
{
  RteStub_Ctrl.IgnitionOn_calls++;
  if (data != NULL_PTR) { *data = RteStub_Ctrl.IgnitionOn_value; }
  return RteStub_Ctrl.IgnitionOn_ret;
}

Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterDutyCycle_Duty(DutyCycle_T data)
{
  RteStub_Ctrl.Duty_calls++;
  RteStub_Ctrl.Duty_last = data;
  RTESTUB_HIST_PUSH(RteStub_Ctrl.Duty_hist, RteStub_Ctrl.Duty_hist_n, data);
  return RteStub_Ctrl.Duty_ret;
}

Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_ActiveLevel(HeatingLevel_T data)
{
  RteStub_Ctrl.ActiveLevel_calls++;
  RteStub_Ctrl.ActiveLevel_last = data;
  RTESTUB_HIST_PUSH(RteStub_Ctrl.ActiveLevel_hist, RteStub_Ctrl.ActiveLevel_hist_n, data);
  return RteStub_Ctrl.ActiveLevel_ret;
}

Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_State(HeaterState_T data)
{
  RteStub_Ctrl.State_calls++;
  RteStub_Ctrl.State_last = data;
  RTESTUB_HIST_PUSH(RteStub_Ctrl.State_hist, RteStub_Ctrl.State_hist_n, data);
  return RteStub_Ctrl.State_ret;
}

Std_ReturnType Rte_Call_SeatHeaterCtrl_RP_HeaterConfig_GetConfig(HeaterConfig_T *Config)
{
  Std_ReturnType ret = RteStub_Ctrl.GetConfig_ret;
  RteStub_Ctrl.GetConfig_calls++;
  if (Config != NULL_PTR) { *Config = RteStub_Ctrl.GetConfig_value; }
  if (RteStub_Ctrl.GetConfig_cb != NULL_PTR)
  {
    ret = RteStub_Ctrl.GetConfig_cb(Config);
  }
  return ret;
}
