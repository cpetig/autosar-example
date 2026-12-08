#include <string.h>
#include "Rte_Stub_SeatTempSensor.h"
#include "Rte_SeatTempSensor.h"

RteStub_Sensor_T RteStub_Sensor;

void RteStub_SeatTempSensor_ClearCaptures(void)
{
  RteStub_Sensor.ReadAdc_calls = 0U;
  RteStub_Sensor.SeatTemp_calls = 0U;
  memset(&RteStub_Sensor.SeatTemp_last, 0, sizeof(RteStub_Sensor.SeatTemp_last));
  memset(RteStub_Sensor.SeatTemp_hist, 0, sizeof(RteStub_Sensor.SeatTemp_hist));
  RteStub_Sensor.SeatTemp_hist_n = 0U;
}

void RteStub_SeatTempSensor_Reset(void)
{
  memset(&RteStub_Sensor, 0, sizeof(RteStub_Sensor));
  RteStub_Sensor.ReadAdc_ret  = RTE_E_OK;
  RteStub_Sensor.SeatTemp_ret = RTE_E_OK;
}

Std_ReturnType Rte_Call_SeatTempSensor_RP_TempAdc_ReadAdc(AdcValue_T *Value)
{
  Std_ReturnType ret = RteStub_Sensor.ReadAdc_ret;
  RteStub_Sensor.ReadAdc_calls++;
  if (Value != NULL_PTR)
  {
    *Value = RteStub_Sensor.ReadAdc_value;
  }
  if (RteStub_Sensor.ReadAdc_cb != NULL_PTR)
  {
    ret = RteStub_Sensor.ReadAdc_cb(Value);
  }
  return ret;
}

Std_ReturnType Rte_Write_SeatTempSensor_PP_SeatTemperature_SeatTemp(const SeatTemperature_T *data)
{
  RteStub_Sensor.SeatTemp_calls++;
  if (data != NULL_PTR)
  {
    RteStub_Sensor.SeatTemp_last = *data;
    RTESTUB_HIST_PUSH(RteStub_Sensor.SeatTemp_hist, RteStub_Sensor.SeatTemp_hist_n, *data);
  }
  return RteStub_Sensor.SeatTemp_ret;
}
