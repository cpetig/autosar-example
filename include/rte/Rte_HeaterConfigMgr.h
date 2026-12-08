/**
 * @file Rte_HeaterConfigMgr.h
 * @brief RTE API of SWC type HeaterConfigMgr (contract-phase style header).
 *
 * Ports:
 *   PP_HeaterConfig server HeaterConfig_I .GetConfig(OUT HeaterConfig_T Config)
 *                                         .SetConfig(IN  HeaterConfig_T Config)
 *
 * The component has no required ports, hence no Rte_ calls.
 */
#ifndef RTE_HEATERCONFIGMGR_H
#define RTE_HEATERCONFIGMGR_H

#include "Rte_Type.h"

/* --- runnable entities ------------------------------------------------- */
void HeaterConfigMgr_Init(void);  /* InitEvent */
/* OperationInvokedEvent PP_HeaterConfig.GetConfig */
Std_ReturnType HeaterConfigMgr_GetConfig(HeaterConfig_T *Config);
/* OperationInvokedEvent PP_HeaterConfig.SetConfig */
Std_ReturnType HeaterConfigMgr_SetConfig(const HeaterConfig_T *Config);

#endif /* RTE_HEATERCONFIGMGR_H */
