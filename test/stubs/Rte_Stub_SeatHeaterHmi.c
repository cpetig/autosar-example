#include <string.h>
#include "Rte_Stub_SeatHeaterHmi.h"
#include "Rte_SeatHeaterHmi.h"

RteStub_Hmi_T RteStub_Hmi;

void RteStub_SeatHeaterHmi_ClearCaptures(void)
{
  RteStub_Hmi.ReadDio_calls        = 0U;
  RteStub_Hmi.ReadDio_arg_was_null = FALSE;
  RteStub_Hmi.Level_calls          = 0U;
  RteStub_Hmi.Level_last           = 0U;
  memset(RteStub_Hmi.Level_hist, 0, sizeof(RteStub_Hmi.Level_hist));
  RteStub_Hmi.Level_hist_n         = 0U;
  RteStub_Hmi.State_calls          = 0U;
}

void RteStub_SeatHeaterHmi_Reset(void)
{
  memset(&RteStub_Hmi, 0, sizeof(RteStub_Hmi));
  RteStub_Hmi.ReadDio_ret     = RTE_E_OK;
  RteStub_Hmi.Level_ret       = RTE_E_OK;
  RteStub_Hmi.State_ret       = RTE_E_OK;
  RteStub_Hmi.ReadDio_value   = FALSE;
  RteStub_Hmi.State_value     = HEATER_STATE_OFF;
}

Std_ReturnType Rte_Call_SeatHeaterHmi_RP_ButtonDio_ReadDio(boolean *Level)
{
  Std_ReturnType ret = RteStub_Hmi.ReadDio_ret;
  RteStub_Hmi.ReadDio_calls++;
  RteStub_Hmi.ReadDio_arg_was_null = (Level == NULL_PTR) ? TRUE : FALSE;
  if (Level != NULL_PTR)
  {
    *Level = RteStub_Hmi.ReadDio_value;
  }
  if (RteStub_Hmi.ReadDio_cb != NULL_PTR)
  {
    ret = RteStub_Hmi.ReadDio_cb(Level);
  }
  return ret;
}

Std_ReturnType Rte_Write_SeatHeaterHmi_PP_HeatingRequest_Level(HeatingLevel_T data)
{
  RteStub_Hmi.Level_calls++;
  RteStub_Hmi.Level_last = data;
  RTESTUB_HIST_PUSH(RteStub_Hmi.Level_hist, RteStub_Hmi.Level_hist_n, data);
  return RteStub_Hmi.Level_ret;
}

Std_ReturnType Rte_Read_SeatHeaterHmi_RP_HeaterStatus_State(HeaterState_T *data)
{
  RteStub_Hmi.State_calls++;
  if (data != NULL_PTR)
  {
    *data = RteStub_Hmi.State_value;
  }
  return RteStub_Hmi.State_ret;
}
