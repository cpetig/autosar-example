/**
 * @file Rte.h
 * @brief RTE standard return codes (SWS_Rte, "Std_ReturnType" interpretation).
 *
 * Bit 7: immediate infrastructure error, bit 6: overlayed error flag,
 * bits 0..5: application error / RTE status.
 */
#ifndef RTE_H
#define RTE_H

#include "Std_Types.h"

#define RTE_E_OK               ((Std_ReturnType)0U)
#define RTE_E_INVALID          ((Std_ReturnType)1U)
#define RTE_E_LOST_DATA        ((Std_ReturnType)64U)  /* overlayed */
#define RTE_E_MAX_AGE_EXCEEDED ((Std_ReturnType)64U)  /* overlayed */
#define RTE_E_COM_STOPPED      ((Std_ReturnType)128U)
#define RTE_E_TIMEOUT          ((Std_ReturnType)129U)
#define RTE_E_LIMIT            ((Std_ReturnType)130U)
#define RTE_E_NO_DATA          ((Std_ReturnType)131U)
#define RTE_E_TRANSMIT_ACK     ((Std_ReturnType)132U)
#define RTE_E_NEVER_RECEIVED   ((Std_ReturnType)133U)
#define RTE_E_UNCONNECTED      ((Std_ReturnType)134U)

/** Mask to strip the overlayed-error flag from a return code. */
#define RTE_E_OVERLAYED_FLAG   ((Std_ReturnType)0x40U)

/** TRUE if the return code signals an immediate (hard) infrastructure error. */
#define Rte_IsInfrastructureError(status) ((uint8)((status) & 0x80U) != 0U)
/** TRUE if the overlayed error flag is set (data delivered, but e.g. too old). */
#define Rte_HasOverlayedError(status)     ((uint8)((status) & 0x40U) != 0U)
/** Application error part of a return code (bits 0..5). */
#define Rte_ApplicationError(status)      ((uint8)((status) & 0x3FU))

#endif /* RTE_H */
