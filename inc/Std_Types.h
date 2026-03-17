/**
 * @file Std_Types.h
 * @brief AUTOSAR-inspired standard type definitions.
 *
 * Provides the standard return type, PDU information structure, and
 * common status constants used across all communication stack layers.
 * Depends only on Platform_Types.h.
 */

#ifndef STD_TYPES_H
#define STD_TYPES_H

#include "Platform_Types.h"

/** @brief Standard return type used by all stack APIs. */
typedef uint8 Std_ReturnType;

/** @brief Successful operation return value. */
#define E_OK     (0u)

/** @brief Failed operation return value. */
#define E_NOT_OK (1u)

/** @brief Logical high signal level. */
#define STD_HIGH (1u)

/** @brief Logical low signal level. */
#define STD_LOW  (0u)

/**
 * @brief PDU (Protocol Data Unit) information structure.
 *
 * Carries a pointer to the SDU (Service Data Unit) payload and its length.
 * Used as the primary data container passed between stack layers.
 */
typedef struct {
    uint8  *SduDataPtr; /**< Pointer to the SDU payload buffer. */
    uint16  SduLength;  /**< Length of the SDU payload in bytes. */
} PduInfoType;

/** @brief PDU identifier type used to reference PDUs in routing tables and APIs. */
typedef uint16 PduIdType;

#endif /* STD_TYPES_H */
