/**
 * @file SeatHeaterActuator.c
 * @brief SWC SeatHeaterActuator - drives the heater mat PWM via the IoHwAb.
 *
 * Triggered by a DataReceivedEvent on RP_HeaterDutyCycle.Duty.
 * - Out-of-range or unreadable duty cycles are replaced by 0 % (safe state).
 * - Soft start: an increase is limited to SEATHEATERACTUATOR_MAX_STEP per
 *   activation to limit inrush current; decreases are applied immediately.
 */
#include "Rte_SeatHeaterActuator.h"

#define SEATHEATERACTUATOR_MAX_STEP ((DutyCycle_T)20U)

static DutyCycle_T Act_Output;

void SeatHeaterActuator_Init(void)
{
  Act_Output = 0U;
  (void)Rte_Call_RP_HeaterPwm_SetPwmDuty(Act_Output);
}

void SeatHeaterActuator_OnDutyReceived(void)
{
  DutyCycle_T request = 0U;

  if (Rte_Read_RP_HeaterDutyCycle_Duty(&request) != RTE_E_OK)
  {
    request = 0U;
  }
  if (request > DutyCycle_T_UpperLimit)
  {
    request = 0U;
  }

  if ((request > Act_Output) && ((request - Act_Output) > SEATHEATERACTUATOR_MAX_STEP))
  {
    request = (DutyCycle_T)(Act_Output + SEATHEATERACTUATOR_MAX_STEP);
  }

  if (Rte_Call_RP_HeaterPwm_SetPwmDuty(request) == RTE_E_OK)
  {
    Act_Output = request;
  }
  else
  {
    /* Hardware not updated: retry with the next received value. Assume the
       worst case for the soft-start reference (output unchanged). */
  }
}
