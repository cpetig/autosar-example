/**
 * @file SeatHeaterCtrl.c
 * @brief SWC SeatHeaterCtrl - closed-loop seat heater controller.
 *
 * Every 100 ms:
 *  1. Read request level, vehicle state and seat temperature (S/R).
 *  2. Fetch the calibration from HeaterConfigMgr (synchronous C/S call).
 *  3. Detect and latch faults (over-temperature, sensor, configuration).
 *  4. Decide the operating state: FAULT > INHIBITED > OFF > ACTIVE.
 *  5. In ACTIVE run a PI controller towards the level's target temperature.
 *     After MaxHighLevelTime above LOW the effective level steps down to LOW.
 *  6. Write duty cycle and status (S/R).
 *
 * Diagnostics (server of HeaterDiagnostics_I):
 *  - GetFaultStatus returns the latched fault bits and the fault counter.
 *  - ClearFaults clears the latch, but refuses (E_NOT_OK) while a fault
 *    condition is still present.
 */
#include "Rte_SeatHeaterCtrl.h"

#define CTRL_CYCLE_PER_SECOND  10U          /* 100 ms task */
#define CTRL_KP_DIV            2            /* P part: 0.5 %   per 0.1 degC */
#define CTRL_KI_DIV            20           /* I part: 0.05 %  per 0.1 degC*cycle */
#define CTRL_INTEG_MAX         2000         /* anti windup: I part <= 100 % */

static HeaterConfig_T      Ctrl_Cfg;
static HeaterFaultFlags_T  Ctrl_Faults;
static Counter_T           Ctrl_FaultCounter;
static HeaterFaultFlags_T  Ctrl_PresentConditions;
static HeatingLevel_T      Ctrl_LastRequest;
static uint32              Ctrl_HighLevelTicks;
static sint32              Ctrl_Integ;

static Temperature_T Ctrl_TargetFor(HeatingLevel_T level)
{
  Temperature_T target;

  switch (level)
  {
    case HEATING_LEVEL_LOW:    target = Ctrl_Cfg.TargetTempLow;    break;
    case HEATING_LEVEL_MEDIUM: target = Ctrl_Cfg.TargetTempMedium; break;
    case HEATING_LEVEL_HIGH:   target = Ctrl_Cfg.TargetTempHigh;   break;
    default:                   target = Temperature_T_LowerLimit;  break;
  }
  return target;
}

static DutyCycle_T Ctrl_PiStep(Temperature_T target, Temperature_T actual)
{
  sint32 err = (sint32)target - (sint32)actual;
  sint32 duty;

  Ctrl_Integ += err;
  if (Ctrl_Integ < 0)
  {
    Ctrl_Integ = 0;
  }
  else if (Ctrl_Integ > CTRL_INTEG_MAX)
  {
    Ctrl_Integ = CTRL_INTEG_MAX;
  }
  else
  {
    /* within limits */
  }

  duty = (err / CTRL_KP_DIV) + (Ctrl_Integ / CTRL_KI_DIV);
  if (duty < 0)
  {
    duty = 0;
  }
  else if (duty > (sint32)DutyCycle_T_UpperLimit)
  {
    duty = (sint32)DutyCycle_T_UpperLimit;
  }
  else
  {
    /* within limits */
  }
  return (DutyCycle_T)duty;
}

static void Ctrl_LatchFaults(HeaterFaultFlags_T conditions)
{
  HeaterFaultFlags_T newFaults = (HeaterFaultFlags_T)(conditions & (HeaterFaultFlags_T)~Ctrl_Faults);

  if ((newFaults != 0U) && (Ctrl_FaultCounter < 255U))
  {
    Ctrl_FaultCounter++;
  }
  Ctrl_Faults |= conditions;
}

void SeatHeaterCtrl_Init(void)
{
  Ctrl_Cfg.TargetTempLow     = 0;
  Ctrl_Cfg.TargetTempMedium  = 0;
  Ctrl_Cfg.TargetTempHigh    = 0;
  Ctrl_Cfg.OverTempLimit     = 0;
  Ctrl_Cfg.MaxHighLevelTime  = 0U;
  Ctrl_Cfg.MinBatteryVoltage = Voltage_T_UpperLimit;
  Ctrl_Faults            = 0U;
  Ctrl_FaultCounter      = 0U;
  Ctrl_PresentConditions = 0U;
  Ctrl_LastRequest       = HEATING_LEVEL_OFF;
  Ctrl_HighLevelTicks    = 0U;
  Ctrl_Integ             = 0;

  (void)Rte_Write_PP_HeaterDutyCycle_Duty(0U);
  (void)Rte_Write_PP_HeaterStatus_ActiveLevel(HEATING_LEVEL_OFF);
  (void)Rte_Write_PP_HeaterStatus_State(HEATER_STATE_OFF);
}

void SeatHeaterCtrl_Run100ms(void)
{
  HeatingLevel_T    request    = HEATING_LEVEL_OFF;
  Voltage_T         voltage    = 0U;
  boolean           ignition   = FALSE;
  SeatTemperature_T temp       = { 0, QUALIFIER_INIT };
  HeaterConfig_T    cfg;
  Std_ReturnType    tempStatus;
  boolean           sensorValid;
  HeaterFaultFlags_T conditions = 0U;
  HeaterState_T     state;
  HeatingLevel_T    activeLevel = HEATING_LEVEL_OFF;
  DutyCycle_T       duty        = 0U;

  /* 1. inputs ------------------------------------------------------------ */
  if ((Rte_Read_RP_HeatingRequest_Level(&request) != RTE_E_OK) || (request > HEATING_LEVEL_HIGH))
  {
    request = HEATING_LEVEL_OFF;
  }
  if (Rte_Read_RP_VehicleState_BatteryVoltage(&voltage) != RTE_E_OK)
  {
    voltage = 0U;
  }
  if (Rte_Read_RP_VehicleState_IgnitionOn(&ignition) != RTE_E_OK)
  {
    ignition = FALSE;
  }
  tempStatus = Rte_Read_RP_SeatTemperature_SeatTemp(&temp);

  /* 2. calibration --------------------------------------------------------- */
  if (Rte_Call_RP_HeaterConfig_GetConfig(&cfg) == RTE_E_OK)
  {
    Ctrl_Cfg = cfg;
  }
  else
  {
    conditions |= FAULT_CONFIG_BflMask;
  }

  /* 3. fault detection ----------------------------------------------------- */
  sensorValid = ((tempStatus == RTE_E_OK) && (temp.Qualifier == QUALIFIER_VALID)) ? TRUE : FALSE;
  if ((tempStatus != RTE_E_OK) ||
      ((temp.Qualifier != QUALIFIER_VALID) && (temp.Qualifier != QUALIFIER_INIT)))
  {
    conditions |= FAULT_SENSOR_BflMask;  /* includes alive timeout (RTE_E_MAX_AGE_EXCEEDED) */
  }
  if ((sensorValid == TRUE) && ((conditions & FAULT_CONFIG_BflMask) == 0U) &&
      (temp.Value >= Ctrl_Cfg.OverTempLimit))
  {
    conditions |= FAULT_OVERTEMP_BflMask;
  }
  Ctrl_PresentConditions = conditions;
  Ctrl_LatchFaults(conditions);

  /* 4./5. state machine and control --------------------------------------- */
  if (request != Ctrl_LastRequest)
  {
    Ctrl_LastRequest    = request;
    Ctrl_HighLevelTicks = 0U;
  }

  if (Ctrl_Faults != 0U)
  {
    state = HEATER_STATE_FAULT;
  }
  else if ((ignition == FALSE) || (voltage < Ctrl_Cfg.MinBatteryVoltage))
  {
    state = HEATER_STATE_INHIBITED;
  }
  else if (request == HEATING_LEVEL_OFF)
  {
    state = HEATER_STATE_OFF;
  }
  else
  {
    state       = HEATER_STATE_ACTIVE;
    activeLevel = request;

    if (request > HEATING_LEVEL_LOW)
    {
      if (Ctrl_HighLevelTicks < ((uint32)Ctrl_Cfg.MaxHighLevelTime * CTRL_CYCLE_PER_SECOND))
      {
        Ctrl_HighLevelTicks++;
      }
      else
      {
        activeLevel = HEATING_LEVEL_LOW;  /* comfort time elapsed: step down */
      }
    }

    if (sensorValid == TRUE)
    {
      duty = Ctrl_PiStep(Ctrl_TargetFor(activeLevel), temp.Value);
    }
    /* else: sensor still initialising -> wait with 0 % */
  }

  if (state != HEATER_STATE_ACTIVE)
  {
    Ctrl_Integ = 0;
  }

  /* 6. outputs ------------------------------------------------------------- */
  (void)Rte_Write_PP_HeaterDutyCycle_Duty(duty);
  (void)Rte_Write_PP_HeaterStatus_ActiveLevel(activeLevel);
  (void)Rte_Write_PP_HeaterStatus_State(state);
}

Std_ReturnType SeatHeaterCtrl_GetFaultStatus(HeaterFaultStatus_T *Status)
{
  if (Status == NULL_PTR)
  {
    return RTE_E_HeaterDiagnostics_I_E_NOT_OK;
  }
  Status->FaultFlags   = Ctrl_Faults;
  Status->FaultCounter = Ctrl_FaultCounter;
  return RTE_E_OK;
}

Std_ReturnType SeatHeaterCtrl_ClearFaults(void)
{
  if (Ctrl_PresentConditions != 0U)
  {
    return RTE_E_HeaterDiagnostics_I_E_NOT_OK;
  }
  Ctrl_Faults = 0U;
  return RTE_E_OK;
}
