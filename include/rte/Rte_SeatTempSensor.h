/**
 * @file Rte_SeatTempSensor.h
 * @brief RTE API of SWC type SeatTempSensor (contract-phase style header).
 *
 * Ports:
 *   RP_TempAdc         client IoHwAb_Adc_I      .ReadAdc(OUT AdcValue_T Value)
 *   PP_SeatTemperature sender SeatTemperature_I .SeatTemp
 */
#ifndef RTE_SEATTEMPSENSOR_H
#define RTE_SEATTEMPSENSOR_H

#include "Rte_Type.h"

/* --- runnable entities ------------------------------------------------- */
void SeatTempSensor_Init(void);      /* InitEvent */
void SeatTempSensor_Run100ms(void);  /* TimingEvent 100 ms */

/* --- RTE API (component-prefixed implementation) ---------------------- */
Std_ReturnType Rte_Call_SeatTempSensor_RP_TempAdc_ReadAdc(AdcValue_T *Value);
Std_ReturnType Rte_Write_SeatTempSensor_PP_SeatTemperature_SeatTemp(const SeatTemperature_T *data);

/* --- short names used by the SWC code --------------------------------- */
#define Rte_Call_RP_TempAdc_ReadAdc              Rte_Call_SeatTempSensor_RP_TempAdc_ReadAdc
#define Rte_Write_PP_SeatTemperature_SeatTemp    Rte_Write_SeatTempSensor_PP_SeatTemperature_SeatTemp

#endif /* RTE_SEATTEMPSENSOR_H */
