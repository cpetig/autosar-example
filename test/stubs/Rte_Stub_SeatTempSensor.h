/**
 * @file Rte_Stub_SeatTempSensor.h
 * @brief Hand-written RTE stub for SeatTempSensor (implements the Rte_* API of
 *        include/rte/Rte_SeatTempSensor.h). One global state struct: RteStub_Sensor.
 */
#ifndef RTE_STUB_SEATTEMPSENSOR_H
#define RTE_STUB_SEATTEMPSENSOR_H

#include "RteStub_Common.h"

typedef struct
{
  /* Rte_Call_..._RP_TempAdc_ReadAdc(OUT AdcValue_T *Value) */
  AdcValue_T     ReadAdc_value;                          /**< injected OUT value (always written) */
  Std_ReturnType ReadAdc_ret;
  uint32         ReadAdc_calls;
  Std_ReturnType (*ReadAdc_cb)(AdcValue_T *Value);

  /* Rte_Write_..._PP_SeatTemperature_SeatTemp(const SeatTemperature_T *) (value is copied) */
  Std_ReturnType    SeatTemp_ret;
  uint32            SeatTemp_calls;
  SeatTemperature_T SeatTemp_last;
  SeatTemperature_T SeatTemp_hist[RTESTUB_HIST_LEN];
  uint8             SeatTemp_hist_n;
} RteStub_Sensor_T;

extern RteStub_Sensor_T RteStub_Sensor;

/** Restore defaults: RTE_E_OK everywhere, ADC value 0, no callbacks. */
void RteStub_SeatTempSensor_Reset(void);
/** Clear call counters and histories; injected values/return codes/callbacks stay. */
void RteStub_SeatTempSensor_ClearCaptures(void);

#endif
