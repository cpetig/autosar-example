/**
 * @file Rte_SeatHeaterHmi.h
 * @brief RTE API of SWC type SeatHeaterHmi (contract-phase style header).
 *
 * Ports:
 *   RP_ButtonDio      client   IoHwAb_Dio_I       .ReadDio(OUT boolean Level)
 *   PP_HeatingRequest sender   HeatingRequest_I   .Level
 *   RP_HeaterStatus   receiver HeaterStatus_I     .State (ActiveLevel unused)
 */
#ifndef RTE_SEATHEATERHMI_H
#define RTE_SEATHEATERHMI_H

#include "Rte_Type.h"

/* --- runnable entities ------------------------------------------------- */
void SeatHeaterHmi_Init(void);     /* InitEvent */
void SeatHeaterHmi_Run10ms(void);  /* TimingEvent 10 ms */

/* --- RTE API (component-prefixed implementation) ---------------------- */
Std_ReturnType Rte_Call_SeatHeaterHmi_RP_ButtonDio_ReadDio(boolean *Level);
Std_ReturnType Rte_Write_SeatHeaterHmi_PP_HeatingRequest_Level(HeatingLevel_T data);
Std_ReturnType Rte_Read_SeatHeaterHmi_RP_HeaterStatus_State(HeaterState_T *data);

/* --- short names used by the SWC code --------------------------------- */
#define Rte_Call_RP_ButtonDio_ReadDio          Rte_Call_SeatHeaterHmi_RP_ButtonDio_ReadDio
#define Rte_Write_PP_HeatingRequest_Level      Rte_Write_SeatHeaterHmi_PP_HeatingRequest_Level
#define Rte_Read_RP_HeaterStatus_State         Rte_Read_SeatHeaterHmi_RP_HeaterStatus_State

#endif /* RTE_SEATHEATERHMI_H */
