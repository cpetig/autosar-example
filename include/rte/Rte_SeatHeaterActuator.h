/**
 * @file Rte_SeatHeaterActuator.h
 * @brief RTE API of SWC type SeatHeaterActuator (contract-phase style header).
 *
 * Ports:
 *   RP_HeaterDutyCycle receiver HeaterDutyCycle_I .Duty
 *   RP_HeaterPwm       client   IoHwAb_Pwm_I      .SetPwmDuty(IN DutyCycle_T Duty)
 */
#ifndef RTE_SEATHEATERACTUATOR_H
#define RTE_SEATHEATERACTUATOR_H

#include "Rte_Type.h"

/* --- runnable entities ------------------------------------------------- */
void SeatHeaterActuator_Init(void);            /* InitEvent */
void SeatHeaterActuator_OnDutyReceived(void);  /* DataReceivedEvent RP_HeaterDutyCycle.Duty */

/* --- RTE API (component-prefixed implementation) ---------------------- */
Std_ReturnType Rte_Read_SeatHeaterActuator_RP_HeaterDutyCycle_Duty(DutyCycle_T *data);
Std_ReturnType Rte_Call_SeatHeaterActuator_RP_HeaterPwm_SetPwmDuty(DutyCycle_T Duty);

/* --- short names used by the SWC code --------------------------------- */
#define Rte_Read_RP_HeaterDutyCycle_Duty    Rte_Read_SeatHeaterActuator_RP_HeaterDutyCycle_Duty
#define Rte_Call_RP_HeaterPwm_SetPwmDuty    Rte_Call_SeatHeaterActuator_RP_HeaterPwm_SetPwmDuty

#endif /* RTE_SEATHEATERACTUATOR_H */
