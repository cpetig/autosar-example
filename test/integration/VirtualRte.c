/**
 * @file VirtualRte.c
 * @brief Host implementation of the component-prefixed RTE API for the
 *        complete SeatHeaterComposition (see VirtualRte.h).
 *
 * Every assembly connector of arxml/SeatHeater_Composition.arxml maps to one
 * buffer (S/R) or one direct function call (C/S) below.
 */
#include "VirtualRte.h"
#include "Rte_SeatHeaterHmi.h"
#include "Rte_SeatTempSensor.h"
#include "Rte_SeatHeaterCtrl.h"
#include "Rte_HeaterConfigMgr.h"
#include "Rte_SeatHeaterActuator.h"
#include "Rte_IoHwAb_SeatHeater.h"
#include "IoHwAb_SeatHeater_Sim.h"

/* Alive timeout of SeatHeaterCtrl.RP_SeatTemperature: 0.5 s = 50 ticks of 10 ms */
#define VRTE_SEATTEMP_ALIVE_TIMEOUT_TICKS 50U

/* Plant model (per 100 ms step) */
#define PLANT_AMBIENT_DEGC     20.0f
#define PLANT_HEAT_PER_PERCENT  0.004f   /* degC per % duty and step   */
#define PLANT_LOSS_FACTOR       0.002f   /* fraction of (T - ambient)   */

/* ------------------------------------------------------------------------ */
/* connector buffers, initialised from the ARXML init values                */
/* ------------------------------------------------------------------------ */
static HeatingLevel_T    Buf_HeatingRequest_Level;   /* Hmi  -> Ctrl     */
static SeatTemperature_T Buf_SeatTemperature;        /* Sens -> Ctrl     */
static uint32            Buf_SeatTemperature_Age;    /* ticks since write */
static DutyCycle_T       Buf_HeaterDutyCycle_Duty;   /* Ctrl -> Actuator */
static boolean           Evt_HeaterDutyCycle_Received;
static HeatingLevel_T    Buf_HeaterStatus_ActiveLevel; /* Ctrl -> Hmi    */
static HeaterState_T     Buf_HeaterStatus_State;
static Voltage_T         Buf_VehicleState_BatteryVoltage; /* outer -> Ctrl */
static boolean           Buf_VehicleState_IgnitionOn;

/* simulation state */
static uint32     Sim_Tick;
static boolean    Sim_SensorScheduled;
static boolean    Sim_AdcOverride;
static AdcValue_T Sim_AdcOverrideValue;
static float      Plant_TempDegC;

/* ======================================================================== */
/* SeatHeaterHmi                                                            */
/* ======================================================================== */
Std_ReturnType Rte_Call_SeatHeaterHmi_RP_ButtonDio_ReadDio(boolean *Level)
{
  return IoHwAb_SeatHeater_ReadDio(Level);
}

Std_ReturnType Rte_Write_SeatHeaterHmi_PP_HeatingRequest_Level(HeatingLevel_T data)
{
  Buf_HeatingRequest_Level = data;
  return RTE_E_OK;
}

Std_ReturnType Rte_Read_SeatHeaterHmi_RP_HeaterStatus_State(HeaterState_T *data)
{
  *data = Buf_HeaterStatus_State;
  return RTE_E_OK;
}

/* ======================================================================== */
/* SeatTempSensor                                                           */
/* ======================================================================== */
Std_ReturnType Rte_Call_SeatTempSensor_RP_TempAdc_ReadAdc(AdcValue_T *Value)
{
  return IoHwAb_SeatHeater_ReadAdc(Value);
}

Std_ReturnType Rte_Write_SeatTempSensor_PP_SeatTemperature_SeatTemp(const SeatTemperature_T *data)
{
  Buf_SeatTemperature     = *data;
  Buf_SeatTemperature_Age = 0U;
  return RTE_E_OK;
}

/* ======================================================================== */
/* SeatHeaterCtrl                                                           */
/* ======================================================================== */
Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_HeatingRequest_Level(HeatingLevel_T *data)
{
  *data = Buf_HeatingRequest_Level;
  return RTE_E_OK;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_SeatTemperature_SeatTemp(SeatTemperature_T *data)
{
  *data = Buf_SeatTemperature;
  /* ALIVE-TIMEOUT: data is still delivered, but flagged as too old */
  return (Buf_SeatTemperature_Age > VRTE_SEATTEMP_ALIVE_TIMEOUT_TICKS) ? RTE_E_MAX_AGE_EXCEEDED : RTE_E_OK;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_VehicleState_BatteryVoltage(Voltage_T *data)
{
  *data = Buf_VehicleState_BatteryVoltage;
  return RTE_E_OK;
}

Std_ReturnType Rte_Read_SeatHeaterCtrl_RP_VehicleState_IgnitionOn(boolean *data)
{
  *data = Buf_VehicleState_IgnitionOn;
  return RTE_E_OK;
}

Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterDutyCycle_Duty(DutyCycle_T data)
{
  Buf_HeaterDutyCycle_Duty     = data;
  Evt_HeaterDutyCycle_Received = TRUE;   /* DataReceivedEvent of the actuator */
  return RTE_E_OK;
}

Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_ActiveLevel(HeatingLevel_T data)
{
  Buf_HeaterStatus_ActiveLevel = data;
  return RTE_E_OK;
}

Std_ReturnType Rte_Write_SeatHeaterCtrl_PP_HeaterStatus_State(HeaterState_T data)
{
  Buf_HeaterStatus_State = data;
  return RTE_E_OK;
}

Std_ReturnType Rte_Call_SeatHeaterCtrl_RP_HeaterConfig_GetConfig(HeaterConfig_T *Config)
{
  return HeaterConfigMgr_GetConfig(Config);
}

/* ======================================================================== */
/* SeatHeaterActuator                                                       */
/* ======================================================================== */
Std_ReturnType Rte_Read_SeatHeaterActuator_RP_HeaterDutyCycle_Duty(DutyCycle_T *data)
{
  *data = Buf_HeaterDutyCycle_Duty;
  return RTE_E_OK;
}

Std_ReturnType Rte_Call_SeatHeaterActuator_RP_HeaterPwm_SetPwmDuty(DutyCycle_T Duty)
{
  return IoHwAb_SeatHeater_SetPwmDuty(Duty);
}

/* ======================================================================== */
/* Plant model and scheduler                                                */
/* ======================================================================== */
static AdcValue_T Plant_TempToAdc(float degC)
{
  /* inverse of the SeatTempSensor characteristic */
  float adc = ((degC * 10.0f + 400.0f) * 4000.0f / 1900.0f) + 50.0f + 0.5f;
  if (adc < 0.0f)
  {
    adc = 0.0f;
  }
  if (adc > 4095.0f)
  {
    adc = 4095.0f;
  }
  return (AdcValue_T)adc;
}

static void Plant_Step100ms(void)
{
  Plant_TempDegC += ((float)IoHwAbSim_GetPwm() * PLANT_HEAT_PER_PERCENT) -
                    ((Plant_TempDegC - PLANT_AMBIENT_DEGC) * PLANT_LOSS_FACTOR);
}

static void VRte_Tick10ms(void)
{
  Sim_Tick++;
  Buf_SeatTemperature_Age++;

  SeatHeaterHmi_Run10ms();

  if ((Sim_Tick % 10U) == 0U)
  {
    IoHwAbSim_SetAdc(Sim_AdcOverride ? Sim_AdcOverrideValue : Plant_TempToAdc(Plant_TempDegC), TRUE);
    if (Sim_SensorScheduled)
    {
      SeatTempSensor_Run100ms();
    }
    SeatHeaterCtrl_Run100ms();
    if (Evt_HeaterDutyCycle_Received)
    {
      Evt_HeaterDutyCycle_Received = FALSE;
      SeatHeaterActuator_OnDutyReceived();
    }
    Plant_Step100ms();
  }
}

void VRte_Init(void)
{
  /* init values (CONSTANT-SPECIFICATIONs in SeatHeater_DataTypes.arxml) */
  Buf_HeatingRequest_Level        = HEATING_LEVEL_OFF;
  Buf_SeatTemperature.Value       = 0;
  Buf_SeatTemperature.Qualifier   = QUALIFIER_INIT;
  Buf_SeatTemperature_Age         = 0U;
  Buf_HeaterDutyCycle_Duty        = 0U;
  Buf_HeaterStatus_ActiveLevel    = HEATING_LEVEL_OFF;
  Buf_HeaterStatus_State          = HEATER_STATE_OFF;
  Buf_VehicleState_BatteryVoltage = 0U;
  Buf_VehicleState_IgnitionOn     = FALSE;

  Sim_Tick             = 0U;
  Sim_SensorScheduled  = TRUE;
  Sim_AdcOverride      = FALSE;
  Sim_AdcOverrideValue = 0U;
  Plant_TempDegC       = PLANT_AMBIENT_DEGC;
  IoHwAbSim_Reset();

  /* InitEvents: servers first, then clients */
  HeaterConfigMgr_Init();
  SeatTempSensor_Init();
  SeatHeaterCtrl_Init();
  SeatHeaterActuator_Init();
  SeatHeaterHmi_Init();
  Evt_HeaterDutyCycle_Received = FALSE;
}

void VRte_RunMs(uint32 ms)
{
  uint32 i;
  for (i = 0U; i < (ms / 10U); i++)
  {
    VRte_Tick10ms();
  }
}

void VRte_SetVehicleState(Voltage_T batteryVoltage, boolean ignitionOn)
{
  Buf_VehicleState_BatteryVoltage = batteryVoltage;
  Buf_VehicleState_IgnitionOn     = ignitionOn;
}

void VRte_PressButton(void)
{
  IoHwAbSim_SetButton(TRUE);
  VRte_RunMs(50U);
  IoHwAbSim_SetButton(FALSE);
  VRte_RunMs(50U);
}

void VRte_OverrideAdc(boolean active, AdcValue_T value)
{
  Sim_AdcOverride      = active;
  Sim_AdcOverrideValue = value;
}

void VRte_SetSensorScheduled(boolean scheduled) { Sim_SensorScheduled = scheduled; }
void VRte_SetPlantTemperature(float degC)       { Plant_TempDegC = degC; }

float          VRte_GetPlantTemperature(void) { return Plant_TempDegC; }
DutyCycle_T    VRte_GetPwm(void)              { return IoHwAbSim_GetPwm(); }
DutyCycle_T    VRte_GetCtrlDuty(void)         { return Buf_HeaterDutyCycle_Duty; }
HeatingLevel_T VRte_GetRequestedLevel(void)   { return Buf_HeatingRequest_Level; }
HeatingLevel_T VRte_GetActiveLevel(void)      { return Buf_HeaterStatus_ActiveLevel; }
HeaterState_T  VRte_GetHeaterState(void)      { return Buf_HeaterStatus_State; }

/* Delegation ports of SeatHeaterComposition */
Std_ReturnType VRte_Diag_GetFaultStatus(HeaterFaultStatus_T *status) { return SeatHeaterCtrl_GetFaultStatus(status); }
Std_ReturnType VRte_Diag_ClearFaults(void)                          { return SeatHeaterCtrl_ClearFaults(); }
Std_ReturnType VRte_Cfg_GetConfig(HeaterConfig_T *cfg)              { return HeaterConfigMgr_GetConfig(cfg); }
Std_ReturnType VRte_Cfg_SetConfig(const HeaterConfig_T *cfg)        { return HeaterConfigMgr_SetConfig(cfg); }
