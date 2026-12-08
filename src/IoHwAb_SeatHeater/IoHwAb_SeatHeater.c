/**
 * @file IoHwAb_SeatHeater.c
 * @brief ECU abstraction component IoHwAb_SeatHeater (host simulation).
 *
 * On target these server runnables would call Adc_/Pwm_/Dio_ MCAL APIs.
 * For host tests they operate on simulated hardware registers.
 */
#include "Rte_IoHwAb_SeatHeater.h"
#include "IoHwAb_SeatHeater_Sim.h"

static AdcValue_T  Sim_Adc;
static boolean     Sim_AdcHealthy;
static boolean     Sim_Button;
static DutyCycle_T Sim_Pwm;
static boolean     Sim_PwmHealthy;

void IoHwAbSim_Reset(void)
{
  Sim_Adc        = 1314U;  /* 20.0 degC */
  Sim_AdcHealthy = TRUE;
  Sim_Button     = FALSE;
  Sim_Pwm        = 0U;
  Sim_PwmHealthy = TRUE;
}

void IoHwAbSim_SetAdc(AdcValue_T value, boolean healthy) { Sim_Adc = value; Sim_AdcHealthy = healthy; }
void IoHwAbSim_SetButton(boolean pressed)                { Sim_Button = pressed; }
void IoHwAbSim_SetPwmHealthy(boolean healthy)            { Sim_PwmHealthy = healthy; }
DutyCycle_T IoHwAbSim_GetPwm(void)                       { return Sim_Pwm; }

Std_ReturnType IoHwAb_SeatHeater_ReadAdc(AdcValue_T *Value)
{
  if ((Value == NULL_PTR) || (Sim_AdcHealthy == FALSE))
  {
    return RTE_E_IoHwAb_Adc_I_E_NOT_OK;
  }
  *Value = Sim_Adc;
  return RTE_E_OK;
}

Std_ReturnType IoHwAb_SeatHeater_SetPwmDuty(DutyCycle_T Duty)
{
  if ((Duty > DutyCycle_T_UpperLimit) || (Sim_PwmHealthy == FALSE))
  {
    return RTE_E_IoHwAb_Pwm_I_E_NOT_OK;
  }
  Sim_Pwm = Duty;
  return RTE_E_OK;
}

Std_ReturnType IoHwAb_SeatHeater_ReadDio(boolean *Level)
{
  if (Level == NULL_PTR)
  {
    return RTE_E_IoHwAb_Dio_I_E_NOT_OK;
  }
  *Level = Sim_Button;
  return RTE_E_OK;
}
