/**
 * @file HeaterConfigMgr.c
 * @brief SWC HeaterConfigMgr - owner of the seat heater calibration.
 *
 * Server of HeaterConfig_I. In a real ECU the configuration would be read
 * from / written to NvM; here it starts from built-in defaults.
 */
#include "Rte_HeaterConfigMgr.h"

/* Plausibility limits for SetConfig */
#define CFG_TARGET_MIN      ((Temperature_T)200)    /* 20.0 degC */
#define CFG_TARGET_MAX      ((Temperature_T)450)    /* 45.0 degC */
#define CFG_OVERTEMP_MAX    ((Temperature_T)700)    /* 70.0 degC */
#define CFG_HIGHTIME_MIN    ((Duration_T)60U)
#define CFG_HIGHTIME_MAX    ((Duration_T)7200U)
#define CFG_MINVOLT_MIN     ((Voltage_T)9000U)
#define CFG_MINVOLT_MAX     ((Voltage_T)13000U)

static const HeaterConfig_T Cfg_Default =
{
  300,     /* TargetTempLow     30.0 degC */
  350,     /* TargetTempMedium  35.0 degC */
  400,     /* TargetTempHigh    40.0 degC */
  550,     /* OverTempLimit     55.0 degC */
  1800U,   /* MaxHighLevelTime  30 min    */
  11500U   /* MinBatteryVoltage 11.5 V    */
};

static HeaterConfig_T Cfg_Active;

static boolean Cfg_IsValid(const HeaterConfig_T *c)
{
  boolean ok = TRUE;

  if ((c->TargetTempLow < CFG_TARGET_MIN) || (c->TargetTempHigh > CFG_TARGET_MAX) ||
      (c->TargetTempLow >= c->TargetTempMedium) || (c->TargetTempMedium >= c->TargetTempHigh))
  {
    ok = FALSE;
  }
  if ((c->OverTempLimit <= c->TargetTempHigh) || (c->OverTempLimit > CFG_OVERTEMP_MAX))
  {
    ok = FALSE;
  }
  if ((c->MaxHighLevelTime < CFG_HIGHTIME_MIN) || (c->MaxHighLevelTime > CFG_HIGHTIME_MAX))
  {
    ok = FALSE;
  }
  if ((c->MinBatteryVoltage < CFG_MINVOLT_MIN) || (c->MinBatteryVoltage > CFG_MINVOLT_MAX))
  {
    ok = FALSE;
  }
  return ok;
}

void HeaterConfigMgr_Init(void)
{
  Cfg_Active = Cfg_Default;
}

Std_ReturnType HeaterConfigMgr_GetConfig(HeaterConfig_T *Config)
{
  if (Config == NULL_PTR)
  {
    return RTE_E_HeaterConfig_I_E_NOT_OK;
  }
  *Config = Cfg_Active;
  return RTE_E_OK;
}

Std_ReturnType HeaterConfigMgr_SetConfig(const HeaterConfig_T *Config)
{
  if (Config == NULL_PTR)
  {
    return RTE_E_HeaterConfig_I_E_NOT_OK;
  }
  if (Cfg_IsValid(Config) == FALSE)
  {
    return RTE_E_HeaterConfig_I_E_INVALID_PARAM;
  }
  Cfg_Active = *Config;
  return RTE_E_OK;
}
