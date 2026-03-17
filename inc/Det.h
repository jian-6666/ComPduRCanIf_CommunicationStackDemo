/**
 * @file Det.h
 * @brief Default Error Tracer (DET) module interface.
 *
 * Provides a single-slot error buffer for capturing and inspecting
 * the most recently reported error across all communication stack layers.
 */

#ifndef DET_H
#define DET_H

#include "Demo_Types.h"

/**
 * @brief Initialize the DET module.
 *
 * Clears the internal error buffer and resets the isSet flag to FALSE.
 */
void Det_Init(void);

/**
 * @brief Report an error to the DET module.
 *
 * Stores the error details in the single-slot buffer and sets isSet to TRUE.
 * Also logs the error via Demo_Log.
 *
 * @param moduleId   ID of the module reporting the error (e.g. COM_MODULE_ID).
 * @param instanceId Instance ID within the reporting module.
 * @param apiId      API ID of the function reporting the error.
 * @param errorCode  Error code (one of the DET_E_* constants).
 */
void Det_ReportError(uint16 moduleId, uint8 instanceId, uint8 apiId, uint8 errorCode);

/**
 * @brief Copy the last stored error to the caller's buffer.
 *
 * @param errorPtr  Pointer to a Det_ErrorType buffer to receive the error.
 *                  If NULL, the call is silently ignored.
 */
void Det_GetLastError(Det_ErrorType *errorPtr);

/**
 * @brief Clear the stored error.
 *
 * Zeros the internal buffer and sets isSet to FALSE.
 */
void Det_Clear(void);

/**
 * @brief Check whether an error is currently stored.
 *
 * @return TRUE if an error is stored, FALSE otherwise.
 */
boolean Det_HasError(void);

/**
 * @brief Update the tick value used in log output.
 *
 * Should be called by the main loop to keep the DET log timestamps current.
 *
 * @param tick  Current system tick value.
 */
void Det_SetCurrentTick(uint32 tick);

#endif /* DET_H */
