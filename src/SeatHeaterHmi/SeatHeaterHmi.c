/**
 * @file SeatHeaterHmi.c
 * @brief SWC SeatHeaterHmi - seat heater push button handling.
 *
 * Every 10 ms the raw button level is read via the IoHwAb (client/server).
 * A press is accepted after SEATHEATERHMI_DEBOUNCE_CYCLES stable samples;
 * each accepted press cycles the requested level OFF->LOW->MEDIUM->HIGH->OFF.
 * If the controller reports FAULT or INHIBITED the request falls back to OFF,
 * so the next press starts again at LOW.
 */
#include "Rte_SeatHeaterHmi.h"

#define SEATHEATERHMI_DEBOUNCE_CYCLES 3U

static boolean        Hmi_StablePressed;
static uint8          Hmi_DebounceCnt;
static HeatingLevel_T Hmi_Level;

void SeatHeaterHmi_Init(void)
{
  Hmi_StablePressed = FALSE;
  Hmi_DebounceCnt   = 0U;
  Hmi_Level         = HEATING_LEVEL_OFF;
  (void)Rte_Write_PP_HeatingRequest_Level(Hmi_Level);
}

void SeatHeaterHmi_Run10ms(void)
{
  boolean       raw   = FALSE;
  HeaterState_T state = HEATER_STATE_OFF;

  /* 1. Feedback from the controller: drop the request if it cannot be served. */
  if (Rte_Read_RP_HeaterStatus_State(&state) == RTE_E_OK)
  {
    if ((state == HEATER_STATE_FAULT) || (state == HEATER_STATE_INHIBITED))
    {
      Hmi_Level = HEATING_LEVEL_OFF;
    }
  }

  /* 2. Button sampling; a failing IoHwAb call counts as "not pressed". */
  if (Rte_Call_RP_ButtonDio_ReadDio(&raw) != RTE_E_OK)
  {
    raw = FALSE;
  }
  raw = (raw != FALSE) ? TRUE : FALSE;

  if (raw == Hmi_StablePressed)
  {
    Hmi_DebounceCnt = 0U;
  }
  else
  {
    Hmi_DebounceCnt++;
    if (Hmi_DebounceCnt >= SEATHEATERHMI_DEBOUNCE_CYCLES)
    {
      Hmi_DebounceCnt   = 0U;
      Hmi_StablePressed = raw;
      if (raw == TRUE)  /* rising edge of the debounced signal */
      {
        Hmi_Level = (HeatingLevel_T)((Hmi_Level + 1U) % (HEATING_LEVEL_HIGH + 1U));
      }
    }
  }

  (void)Rte_Write_PP_HeatingRequest_Level(Hmi_Level);
}
