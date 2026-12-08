#include <string.h>
#include "Rte_Stub_SeatHeaterActuator.h"
#include "Rte_SeatHeaterActuator.h"

RteStub_Act_T RteStub_Act;

void RteStub_SeatHeaterActuator_ClearCaptures(void)
{
  RteStub_Act.Duty_calls        = 0U;
  RteStub_Act.SetPwmDuty_calls  = 0U;
  RteStub_Act.SetPwmDuty_last   = 0U;
  memset(RteStub_Act.SetPwmDuty_hist, 0, sizeof(RteStub_Act.SetPwmDuty_hist));
  RteStub_Act.SetPwmDuty_hist_n = 0U;
}

void RteStub_SeatHeaterActuator_Reset(void)
{
  memset(&RteStub_Act, 0, sizeof(RteStub_Act));
  RteStub_Act.Duty_ret       = RTE_E_OK;
  RteStub_Act.SetPwmDuty_ret = RTE_E_OK;
}

Std_ReturnType Rte_Read_SeatHeaterActuator_RP_HeaterDutyCycle_Duty(DutyCycle_T *data)
{
  RteStub_Act.Duty_calls++;
  if (data != NULL_PTR)
  {
    *data = RteStub_Act.Duty_value;
  }
  return RteStub_Act.Duty_ret;
}

Std_ReturnType Rte_Call_SeatHeaterActuator_RP_HeaterPwm_SetPwmDuty(DutyCycle_T Duty)
{
  Std_ReturnType ret = RteStub_Act.SetPwmDuty_ret;
  RteStub_Act.SetPwmDuty_calls++;
  RteStub_Act.SetPwmDuty_last = Duty;
  RTESTUB_HIST_PUSH(RteStub_Act.SetPwmDuty_hist, RteStub_Act.SetPwmDuty_hist_n, Duty);
  if (RteStub_Act.SetPwmDuty_cb != NULL_PTR)
  {
    ret = RteStub_Act.SetPwmDuty_cb(Duty);
  }
  return ret;
}
