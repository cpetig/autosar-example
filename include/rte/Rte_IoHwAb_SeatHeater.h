/**
 * @file Rte_IoHwAb_SeatHeater.h
 * @brief RTE API of ECU abstraction component IoHwAb_SeatHeater.
 *
 * Ports:
 *   PP_TempAdc   server IoHwAb_Adc_I .ReadAdc(OUT AdcValue_T Value)
 *   PP_HeaterPwm server IoHwAb_Pwm_I .SetPwmDuty(IN DutyCycle_T Duty)
 *   PP_ButtonDio server IoHwAb_Dio_I .ReadDio(OUT boolean Level)
 */
#ifndef RTE_IOHWAB_SEATHEATER_H
#define RTE_IOHWAB_SEATHEATER_H

#include "Rte_Type.h"

/* --- runnable entities ------------------------------------------------- */
Std_ReturnType IoHwAb_SeatHeater_ReadAdc(AdcValue_T *Value);    /* PP_TempAdc.ReadAdc */
Std_ReturnType IoHwAb_SeatHeater_SetPwmDuty(DutyCycle_T Duty);  /* PP_HeaterPwm.SetPwmDuty */
Std_ReturnType IoHwAb_SeatHeater_ReadDio(boolean *Level);       /* PP_ButtonDio.ReadDio */

#endif /* RTE_IOHWAB_SEATHEATER_H */
