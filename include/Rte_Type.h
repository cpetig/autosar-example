/**
 * @file Rte_Type.h
 * @brief Implementation data types of the SeatHeater example.
 *
 * Hand-written equivalent of what an RTE generator would emit from
 * arxml/SeatHeater_DataTypes.arxml. Keep both in sync (checked by
 * tools/check_rte_consistency.py).
 */
#ifndef RTE_TYPE_H
#define RTE_TYPE_H

#include "Rte.h"

/* ------------------------------------------------------------------------ */
/* Primitive implementation data types                                      */
/* ------------------------------------------------------------------------ */

/** Temperature, LINEAR CompuMethod: phys[degC] = raw * 0.1, range -40.0 .. 150.0 degC */
typedef sint16 Temperature_T;
#define Temperature_T_LowerLimit ((Temperature_T)-400)
#define Temperature_T_UpperLimit ((Temperature_T)1500)

/** Raw ADC counts, 12 bit */
typedef uint16 AdcValue_T;
#define AdcValue_T_LowerLimit ((AdcValue_T)0U)
#define AdcValue_T_UpperLimit ((AdcValue_T)4095U)

/** PWM duty cycle in percent, 0 .. 100 */
typedef uint8 DutyCycle_T;
#define DutyCycle_T_LowerLimit ((DutyCycle_T)0U)
#define DutyCycle_T_UpperLimit ((DutyCycle_T)100U)

/** Battery voltage in mV, 0 .. 20000 */
typedef uint16 Voltage_T;
#define Voltage_T_LowerLimit ((Voltage_T)0U)
#define Voltage_T_UpperLimit ((Voltage_T)20000U)

/** Time in seconds, 0 .. 7200 */
typedef uint16 Duration_T;
#define Duration_T_LowerLimit ((Duration_T)0U)
#define Duration_T_UpperLimit ((Duration_T)7200U)

/** Generic counter, saturating */
typedef uint8 Counter_T;

/** Heating level requested by the occupant (TEXTTABLE CompuMethod) */
typedef uint8 HeatingLevel_T;
#ifndef HEATING_LEVEL_OFF
#define HEATING_LEVEL_OFF    ((HeatingLevel_T)0U)
#endif
#ifndef HEATING_LEVEL_LOW
#define HEATING_LEVEL_LOW    ((HeatingLevel_T)1U)
#endif
#ifndef HEATING_LEVEL_MEDIUM
#define HEATING_LEVEL_MEDIUM ((HeatingLevel_T)2U)
#endif
#ifndef HEATING_LEVEL_HIGH
#define HEATING_LEVEL_HIGH   ((HeatingLevel_T)3U)
#endif

/** Signal quality of the seat temperature (TEXTTABLE CompuMethod) */
typedef uint8 SensorQualifier_T;
#ifndef QUALIFIER_VALID
#define QUALIFIER_VALID         ((SensorQualifier_T)0U)
#endif
#ifndef QUALIFIER_INIT
#define QUALIFIER_INIT          ((SensorQualifier_T)1U)
#endif
#ifndef QUALIFIER_SHORT_CIRCUIT
#define QUALIFIER_SHORT_CIRCUIT ((SensorQualifier_T)2U)
#endif
#ifndef QUALIFIER_OPEN_CIRCUIT
#define QUALIFIER_OPEN_CIRCUIT  ((SensorQualifier_T)3U)
#endif
#ifndef QUALIFIER_COMM_ERROR
#define QUALIFIER_COMM_ERROR    ((SensorQualifier_T)4U)
#endif

/** Operating state of the heater controller (TEXTTABLE CompuMethod) */
typedef uint8 HeaterState_T;
#ifndef HEATER_STATE_OFF
#define HEATER_STATE_OFF       ((HeaterState_T)0U)
#endif
#ifndef HEATER_STATE_ACTIVE
#define HEATER_STATE_ACTIVE    ((HeaterState_T)1U)
#endif
#ifndef HEATER_STATE_INHIBITED
#define HEATER_STATE_INHIBITED ((HeaterState_T)2U)
#endif
#ifndef HEATER_STATE_FAULT
#define HEATER_STATE_FAULT     ((HeaterState_T)3U)
#endif

/** Latched fault bits (BITFIELD_TEXTTABLE CompuMethod) */
typedef uint8 HeaterFaultFlags_T;
#ifndef FAULT_OVERTEMP_BflMask
#define FAULT_OVERTEMP_BflMask ((HeaterFaultFlags_T)0x01U)
#endif
#ifndef FAULT_SENSOR_BflMask
#define FAULT_SENSOR_BflMask   ((HeaterFaultFlags_T)0x02U)
#endif
#ifndef FAULT_CONFIG_BflMask
#define FAULT_CONFIG_BflMask   ((HeaterFaultFlags_T)0x04U)
#endif

/* ------------------------------------------------------------------------ */
/* Structured implementation data types                                     */
/* ------------------------------------------------------------------------ */

/** Seat temperature with signal quality */
typedef struct
{
  Temperature_T     Value;
  SensorQualifier_T Qualifier;
} SeatTemperature_T;

/** Calibration of the seat heater (persisted by HeaterConfigMgr) */
typedef struct
{
  Temperature_T TargetTempLow;
  Temperature_T TargetTempMedium;
  Temperature_T TargetTempHigh;
  Temperature_T OverTempLimit;
  Duration_T    MaxHighLevelTime;
  Voltage_T     MinBatteryVoltage;
} HeaterConfig_T;

/** Diagnostic snapshot of the heater controller */
typedef struct
{
  HeaterFaultFlags_T FaultFlags;
  Counter_T          FaultCounter;
} HeaterFaultStatus_T;

/* ------------------------------------------------------------------------ */
/* Application errors of client/server interfaces                           */
/* (RTE_E_<Interface>_<ApplicationError>)                                   */
/* ------------------------------------------------------------------------ */

#define RTE_E_IoHwAb_Adc_I_E_NOT_OK          ((Std_ReturnType)1U)
#define RTE_E_IoHwAb_Pwm_I_E_NOT_OK          ((Std_ReturnType)1U)
#define RTE_E_IoHwAb_Dio_I_E_NOT_OK          ((Std_ReturnType)1U)
#define RTE_E_HeaterConfig_I_E_NOT_OK        ((Std_ReturnType)1U)
#define RTE_E_HeaterConfig_I_E_INVALID_PARAM ((Std_ReturnType)2U)
#define RTE_E_HeaterDiagnostics_I_E_NOT_OK   ((Std_ReturnType)1U)

#endif /* RTE_TYPE_H */
