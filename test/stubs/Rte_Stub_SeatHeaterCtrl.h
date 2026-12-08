/**
 * @file Rte_Stub_SeatHeaterCtrl.h
 * @brief Hand-written RTE stub for SeatHeaterCtrl (implements the Rte_* API of
 *        include/rte/Rte_SeatHeaterCtrl.h). One global state struct: RteStub_Ctrl.
 */
#ifndef RTE_STUB_SEATHEATERCTRL_H
#define RTE_STUB_SEATHEATERCTRL_H

#include "RteStub_Common.h"

typedef struct
{
  /* ---- Rte_Read (injected value, return code, call counter) ---- */
  HeatingLevel_T    Level_value;            /**< RP_HeatingRequest.Level */
  Std_ReturnType    Level_ret;
  uint32            Level_calls;

  SeatTemperature_T SeatTemp_value;         /**< RP_SeatTemperature.SeatTemp (value written even if ret != OK) */
  Std_ReturnType    SeatTemp_ret;           /**< e.g. RTE_E_MAX_AGE_EXCEEDED for an alive timeout */
  uint32            SeatTemp_calls;

  Voltage_T         BatteryVoltage_value;   /**< RP_VehicleState.BatteryVoltage [mV] */
  Std_ReturnType    BatteryVoltage_ret;
  uint32            BatteryVoltage_calls;

  boolean           IgnitionOn_value;       /**< RP_VehicleState.IgnitionOn */
  Std_ReturnType    IgnitionOn_ret;
  uint32            IgnitionOn_calls;

  /* ---- Rte_Write (return code, call counter, last value, history) ---- */
  Std_ReturnType    Duty_ret;               /**< PP_HeaterDutyCycle.Duty */
  uint32            Duty_calls;
  DutyCycle_T       Duty_last;
  DutyCycle_T       Duty_hist[RTESTUB_HIST_LEN];
  uint8             Duty_hist_n;

  Std_ReturnType    ActiveLevel_ret;        /**< PP_HeaterStatus.ActiveLevel */
  uint32            ActiveLevel_calls;
  HeatingLevel_T    ActiveLevel_last;
  HeatingLevel_T    ActiveLevel_hist[RTESTUB_HIST_LEN];
  uint8             ActiveLevel_hist_n;

  Std_ReturnType    State_ret;              /**< PP_HeaterStatus.State */
  uint32            State_calls;
  HeaterState_T     State_last;
  HeaterState_T     State_hist[RTESTUB_HIST_LEN];
  uint8             State_hist_n;

  /* ---- Rte_Call RP_HeaterConfig.GetConfig(OUT HeaterConfig_T *Config) ---- */
  HeaterConfig_T    GetConfig_value;        /**< injected OUT value (always written) */
  Std_ReturnType    GetConfig_ret;
  uint32            GetConfig_calls;
  Std_ReturnType    (*GetConfig_cb)(HeaterConfig_T *Config);
} RteStub_Ctrl_T;

extern RteStub_Ctrl_T RteStub_Ctrl;

/** Restore defaults: RTE_E_OK everywhere; Level OFF, SeatTemp {0, QUALIFIER_VALID}, voltage 0,
 *  ignition FALSE, config all zero; no callbacks. */
void RteStub_SeatHeaterCtrl_Reset(void);
/** Clear call counters and write histories; injected values/return codes/callbacks stay. */
void RteStub_SeatHeaterCtrl_ClearCaptures(void);

#endif
