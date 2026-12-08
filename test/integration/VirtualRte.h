/**
 * @file VirtualRte.h
 * @brief Minimal host "RTE" wiring all SeatHeater SWCs as described in
 *        arxml/SeatHeater_Composition.arxml, plus a thermal seat model.
 *
 * Scheduling (10 ms base tick):
 *   every 10 ms : SeatHeaterHmi_Run10ms
 *   every 100 ms: SeatTempSensor_Run100ms, SeatHeaterCtrl_Run100ms,
 *                 SeatHeaterActuator_OnDutyReceived (DataReceivedEvent),
 *                 plant model step
 */
#ifndef VIRTUAL_RTE_H
#define VIRTUAL_RTE_H

#include "Rte_Type.h"

/** Reset buffers to their ARXML init values, reset hardware sim + plant, run all Init runnables. */
void VRte_Init(void);
/** Advance the system by the given number of milliseconds (multiple of 10). */
void VRte_RunMs(uint32 ms);

/* --- stimuli ------------------------------------------------------------ */
/** Outer composition port RP_VehicleState (delegated to SeatHeaterCtrl). */
void VRte_SetVehicleState(Voltage_T batteryVoltage, boolean ignitionOn);
/** Press and release the seat heater button (held 50 ms, released 50 ms). */
void VRte_PressButton(void);
/** Force a raw ADC value (e.g. 4095 = open circuit). Pass FALSE to return to the plant model. */
void VRte_OverrideAdc(boolean active, AdcValue_T value);
/** Stop / resume scheduling of SeatTempSensor_Run100ms (provokes the alive timeout). */
void VRte_SetSensorScheduled(boolean scheduled);
/** Set the simulated seat temperature directly (degC). */
void VRte_SetPlantTemperature(float degC);

/* --- observation ---------------------------------------------------------- */
float          VRte_GetPlantTemperature(void);   /* degC */
DutyCycle_T    VRte_GetPwm(void);                /* what the hardware sees */
DutyCycle_T    VRte_GetCtrlDuty(void);           /* S/R HeaterDutyCycle.Duty */
HeatingLevel_T VRte_GetRequestedLevel(void);     /* S/R HeatingRequest.Level */
HeatingLevel_T VRte_GetActiveLevel(void);        /* S/R HeaterStatus.ActiveLevel */
HeaterState_T  VRte_GetHeaterState(void);        /* S/R HeaterStatus.State */

/* --- outer server ports (what e.g. a Dcm would call) ---------------------- */
Std_ReturnType VRte_Diag_GetFaultStatus(HeaterFaultStatus_T *status);
Std_ReturnType VRte_Diag_ClearFaults(void);
Std_ReturnType VRte_Cfg_GetConfig(HeaterConfig_T *cfg);
Std_ReturnType VRte_Cfg_SetConfig(const HeaterConfig_T *cfg);

#endif /* VIRTUAL_RTE_H */
