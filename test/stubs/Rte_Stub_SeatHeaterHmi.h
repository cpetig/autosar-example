/**
 * @file Rte_Stub_SeatHeaterHmi.h
 * @brief Hand-written RTE stub for SeatHeaterHmi (implements the Rte_* API of
 *        include/rte/Rte_SeatHeaterHmi.h). One global state struct: RteStub_Hmi.
 */
#ifndef RTE_STUB_SEATHEATERHMI_H
#define RTE_STUB_SEATHEATERHMI_H

#include "RteStub_Common.h"

typedef struct
{
  /* Rte_Call_..._RP_ButtonDio_ReadDio(OUT boolean *Level) */
  boolean        ReadDio_value;                          /**< injected OUT value (always written) */
  Std_ReturnType ReadDio_ret;
  uint32         ReadDio_calls;
  boolean        ReadDio_arg_was_null;                   /**< captured: last Level pointer was NULL */
  Std_ReturnType (*ReadDio_cb)(boolean *Level);

  /* Rte_Write_..._PP_HeatingRequest_Level(HeatingLevel_T) */
  Std_ReturnType Level_ret;
  uint32         Level_calls;
  HeatingLevel_T Level_last;
  HeatingLevel_T Level_hist[RTESTUB_HIST_LEN];
  uint8          Level_hist_n;

  /* Rte_Read_..._RP_HeaterStatus_State(HeaterState_T *) */
  HeaterState_T  State_value;
  Std_ReturnType State_ret;
  uint32         State_calls;
} RteStub_Hmi_T;

extern RteStub_Hmi_T RteStub_Hmi;

/** Restore defaults: all return codes RTE_E_OK, values 0 / HEATING_LEVEL_OFF / HEATER_STATE_OFF, no callbacks. */
void RteStub_SeatHeaterHmi_Reset(void);
/** Clear call counters, captured arguments and histories; injected values/return codes/callbacks stay. */
void RteStub_SeatHeaterHmi_ClearCaptures(void);

#endif
