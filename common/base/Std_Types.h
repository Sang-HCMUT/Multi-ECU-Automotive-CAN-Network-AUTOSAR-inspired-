#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>
#include <stdbool.h>

// AUTOSAR Standard Return Types
typedef uint8_t Std_ReturnType;

#ifndef E_OK
#define E_OK     ((Std_ReturnType)0U)
#endif
#ifndef E_NOT_OK
#define E_NOT_OK ((Std_ReturnType)1U)
#endif

// Standard States
#define STD_LOW     ((uint8_t)0U)
#define STD_HIGH    ((uint8_t)1U)
#define STD_IDLE    ((uint8_t)0U)
#define STD_ACTIVE  ((uint8_t)1U)
#define STD_OFF     ((uint8_t)0U)
#define STD_ON      ((uint8_t)1U)

#endif // STD_TYPES_H
