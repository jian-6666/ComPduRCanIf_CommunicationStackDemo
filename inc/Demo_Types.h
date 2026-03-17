/**
 * @file Demo_Types.h
 * @brief Demo-specific types, module IDs, and DET error code constants.
 *
 * Defines the DET error record structure, AUTOSAR-style module identifiers,
 * and error code constants used by the Default Error Tracer (DET) module
 * and all layers that report errors.
 */

#ifndef DEMO_TYPES_H
#define DEMO_TYPES_H

#include "Std_Types.h"

/* -------------------------------------------------------------------------
 * Module ID constants (AUTOSAR-style, 16-bit)
 * ------------------------------------------------------------------------- */

/** @brief Module ID for the COM layer. */
#define COM_MODULE_ID   (0x00B0u)

/** @brief Module ID for the PduR layer. */
#define PDUR_MODULE_ID  (0x0119u)

/** @brief Module ID for the CanIf layer. */
#define CANIF_MODULE_ID (0x0060u)

/** @brief Module ID for the Application layer. */
#define APP_MODULE_ID   (0x0200u)

/** @brief Module ID for the DET module itself. */
#define DET_MODULE_ID   (0x0015u)

/* -------------------------------------------------------------------------
 * DET error code constants
 * ------------------------------------------------------------------------- */

/** @brief Error code reported when a required pointer parameter is NULL. */
#define DET_E_PARAM_POINTER  (0x01u)

/** @brief Error code reported when a PDU ID is out of the valid range. */
#define DET_E_INVALID_PDU_ID (0x02u)

/** @brief Error code reported when an API is called before module initialization. */
#define DET_E_UNINIT         (0x03u)

/** @brief Error code reported when a TX buffer has no free slots. */
#define DET_E_BUFFER_FULL    (0x04u)

/** @brief Error code reported when an RX PDU timeout threshold is exceeded. */
#define DET_E_TIMEOUT        (0x05u)

/* -------------------------------------------------------------------------
 * DET error record structure
 * ------------------------------------------------------------------------- */

/**
 * @brief Single-slot DET error record.
 *
 * Stores the most recently reported error. The @c isSet flag indicates
 * whether a valid error is currently stored. Use Det_Clear() to reset.
 */
typedef struct {
    uint16  moduleId;   /**< ID of the module that reported the error. */
    uint8   instanceId; /**< Instance ID within the reporting module. */
    uint8   apiId;      /**< API ID of the function that reported the error. */
    uint8   errorCode;  /**< Error code (one of the DET_E_* constants). */
    boolean isSet;      /**< TRUE if a valid error is stored, FALSE otherwise. */
} Det_ErrorType;

#endif /* DEMO_TYPES_H */
