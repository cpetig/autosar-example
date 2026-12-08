/**
 * @file IoHwAb_SeatHeater_Sim.h
 * @brief Host simulation backend of IoHwAb_SeatHeater (replaces MCAL drivers).
 */
#ifndef IOHWAB_SEATHEATER_SIM_H
#define IOHWAB_SEATHEATER_SIM_H

#include "Rte_Type.h"

void        IoHwAbSim_Reset(void);
void        IoHwAbSim_SetAdc(AdcValue_T value, boolean healthy);
void        IoHwAbSim_SetButton(boolean pressed);
void        IoHwAbSim_SetPwmHealthy(boolean healthy);
DutyCycle_T IoHwAbSim_GetPwm(void);

#endif /* IOHWAB_SEATHEATER_SIM_H */
