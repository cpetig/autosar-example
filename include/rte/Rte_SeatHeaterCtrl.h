/**
 * @file Rte_SeatHeaterCtrl.h
 * @brief RTE API of SWC type SeatHeaterCtrl (contract-phase style header).
 *
 * Ports:
 *   RP_HeatingRequest    receiver HeatingRequest_I    .Level
 *   RP_SeatTemperature   receiver SeatTemperature_I   .SeatTemp   (alive timeout 0.5 s)
 *   RP_VehicleState      receiver VehicleState_I      .BatteryVoltage, .IgnitionOn
 *   PP_HeaterDutyCycle   sender   HeaterDutyCycle_I   .Duty
 *   PP_HeaterStatus      sender   HeaterStatus_I      .ActiveLevel, .State
 *   RP_HeaterConfig      client   HeaterConfig_I      .GetConfig
 *   PP_HeaterDiagnostics server   HeaterDiagnostics_I .GetFaultStatus, .ClearFaults
 */
#ifndef RTE_SEATHEATERCTRL_H
#define RTE_SEATHEATERCTRL_H

#include "Rte_Type.h"

/* --- runnable entities ------------------------------------------------- */
void SeatHeaterCtrl_Init(void);      /* InitEvent */
void SeatHeaterCtrl_Run100ms(void);  /* TimingEvent 100 ms */
/* OperationInvokedEvent PP_HeaterDiagnostics.GetFaultStatus */
Std_ReturnType SeatHeaterCtrl_GetFaultStatus(HeaterFaultStatus_T *Status);
/* OperationInvokedEvent PP_HeaterDiagnostics.ClearFaults */
Std_ReturnType SeatHeaterCtrl_ClearFaults(void);

/* --- RTE API (component-prefixed implementation) ---------------------- */
Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_HeatingRequest_Level(HeatingLevel_T *data);
Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_SeatTemperature_SeatTemp(SeatTemperature_T *data);
Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_VehicleState_BatteryVoltage(Voltage_T *data);
Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_VehicleState_IgnitionOn(boolean *data);
Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterDutyCycle_Duty(DutyCycle_T data);
Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_ActiveLevel(HeatingLevel_T data);
Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_State(HeaterState_T data);
Std_ReturnType Rte_Call_SeatHeaterCtrl_RP_HeaterConfig_GetConfig(HeaterConfig_T *Config);

/* --- short names used by the SWC code --------------------------------- */
#define Rte_Read_RP_HeatingRequest_Level          Rte_Read_SeatHeaterCtrl_RP_HeatingRequest_Level
#define Rte_Read_RP_SeatTemperature_SeatTemp      Rte_Read_SeatHeaterCtrl_RP_SeatTemperature_SeatTemp
#define Rte_Read_RP_VehicleState_BatteryVoltage   Rte_Read_SeatHeaterCtrl_RP_VehicleState_BatteryVoltage
#define Rte_Read_RP_VehicleState_IgnitionOn       Rte_Read_SeatHeaterCtrl_RP_VehicleState_IgnitionOn
#define Rte_Write_PP_HeaterDutyCycle_Duty         Rte_Write_SeatHeaterCtrl_PP_HeaterDutyCycle_Duty
#define Rte_Write_PP_HeaterStatus_ActiveLevel     Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_ActiveLevel
#define Rte_Write_PP_HeaterStatus_State           Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_State
#define Rte_Call_RP_HeaterConfig_GetConfig        Rte_Call_SeatHeaterCtrl_RP_HeaterConfig_GetConfig

#endif /* RTE_SEATHEATERCTRL_H */
