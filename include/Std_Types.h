/**
 * @file Std_Types.h
 * @brief Minimal AUTOSAR standard types for host builds (subset of SWS_StandardTypes).
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

#include "Platform_Types.h"

#ifndef NULL_PTR
#define NULL_PTR ((void *)0)
#endif

typedef uint8 Std_ReturnType;

#ifndef E_OK
#define E_OK     0U
#endif
#ifndef E_NOT_OK
#define E_NOT_OK 1U
#endif

#define STD_HIGH 1U
#define STD_LOW  0U

#endif /* STD_TYPES_H */
