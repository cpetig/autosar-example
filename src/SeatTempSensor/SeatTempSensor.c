/**
 * @file SeatTempSensor.c
 * @brief SWC SeatTempSensor - converts the seat NTC ADC value into a temperature.
 *
 * Linearised characteristic (12 bit ADC):
 *   ADC  50  -> -40.0 degC  (raw -400)
 *   ADC 4050 -> 150.0 degC  (raw 1500)
 * Below 50 counts: short circuit, above 4050 counts: open circuit.
 * Electrical faults are debounced over SEATTEMPSENSOR_FAULT_DEBOUNCE samples;
 * meanwhile the last valid value is repeated.
 */
#include "Rte_SeatTempSensor.h"

#define SEATTEMPSENSOR_ADC_MIN          ((AdcValue_T)50U)
#define SEATTEMPSENSOR_ADC_MAX          ((AdcValue_T)4050U)
#define SEATTEMPSENSOR_FAULT_DEBOUNCE   3U

static SeatTemperature_T Sensor_LastOutput;
static uint8             Sensor_FaultCnt;

/** Convert ADC counts within [ADC_MIN, ADC_MAX] to 0.1 degC. */
static Temperature_T Sensor_AdcToTemp(AdcValue_T adc)
{
  sint32 t = (((sint32)adc - (sint32)SEATTEMPSENSOR_ADC_MIN) * 1900) / 4000;
  return (Temperature_T)(t + (sint32)Temperature_T_LowerLimit);
}

void SeatTempSensor_Init(void)
{
  Sensor_LastOutput.Value     = 0;
  Sensor_LastOutput.Qualifier = QUALIFIER_INIT;
  Sensor_FaultCnt             = 0U;
  (void)Rte_Write_PP_SeatTemperature_SeatTemp(&Sensor_LastOutput);
}

void SeatTempSensor_Run100ms(void)
{
  AdcValue_T        adc       = 0U;
  SensorQualifier_T candidate = QUALIFIER_VALID;

  if (Rte_Call_RP_TempAdc_ReadAdc(&adc) != RTE_E_OK)
  {
    candidate = QUALIFIER_COMM_ERROR;
  }
  else if (adc < SEATTEMPSENSOR_ADC_MIN)
  {
    candidate = QUALIFIER_SHORT_CIRCUIT;
  }
  else if (adc > SEATTEMPSENSOR_ADC_MAX)
  {
    candidate = QUALIFIER_OPEN_CIRCUIT;
  }
  else
  {
    /* valid sample */
  }

  if (candidate == QUALIFIER_VALID)
  {
    Sensor_FaultCnt             = 0U;
    Sensor_LastOutput.Value     = Sensor_AdcToTemp(adc);
    Sensor_LastOutput.Qualifier = QUALIFIER_VALID;
  }
  else
  {
    if (Sensor_FaultCnt < SEATTEMPSENSOR_FAULT_DEBOUNCE)
    {
      Sensor_FaultCnt++;
    }
    if (Sensor_FaultCnt >= SEATTEMPSENSOR_FAULT_DEBOUNCE)
    {
      Sensor_LastOutput.Qualifier = candidate;  /* keep last value, report fault */
    }
  }

  (void)Rte_Write_PP_SeatTemperature_SeatTemp(&Sensor_LastOutput);
}
