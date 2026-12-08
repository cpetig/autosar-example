/**
 * @file Rte_Stub_SeatHeaterActuator.h
 * @brief Hand-written RTE stub for SeatHeaterActuator (implements the Rte_* API of
 *        include/rte/Rte_SeatHeaterActuator.h). One global state struct: RteStub_Act.
 */
#ifndef RTE_STUB_SEATHEATERACTUATOR_H
#define RTE_STUB_SEATHEATERACTUATOR_H

#include "RteStub_Common.h"

typedef struct
{
  /* Rte_Read_..._RP_HeaterDutyCycle_Duty(DutyCycle_T *) */
  DutyCycle_T    Duty_value;                             /**< injected value (always written, even with an error code) */
  Std_ReturnType Duty_ret;
  uint32         Duty_calls;

  /* Rte_Call_..._RP_HeaterPwm_SetPwmDuty(IN DutyCycle_T Duty) */
  Std_ReturnType SetPwmDuty_ret;
  uint32         SetPwmDuty_calls;
  DutyCycle_T    SetPwmDuty_last;                        /**< captured IN argument of the last call */
  DutyCycle_T    SetPwmDuty_hist[RTESTUB_HIST_LEN];
  uint8          SetPwmDuty_hist_n;
  Std_ReturnType (*SetPwmDuty_cb)(DutyCycle_T Duty);     /**< e.g. fail depending on the duty */
} RteStub_Act_T;

extern RteStub_Act_T RteStub_Act;

/** Restore defaults: RTE_E_OK everywhere, duty 0, no callback. */
void RteStub_SeatHeaterActuator_Reset(void);
/** Clear call counters, captured arguments and histories; injected values/return codes/callbacks stay. */
void RteStub_SeatHeaterActuator_ClearCaptures(void);

#endif
