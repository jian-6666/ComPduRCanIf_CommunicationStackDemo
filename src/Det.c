/**
 * @file Det.c
 * @brief Default Error Tracer (DET) module implementation.
 *
 * Maintains a single-slot error buffer. The most recently reported error
 * is stored and can be retrieved or cleared by the caller.
 */

#include "Det.h"
#include "Demo_Log.h"

/* -------------------------------------------------------------------------
 * Module-private state
 * ------------------------------------------------------------------------- */

/** @brief Single-slot error buffer. Initialised to all zeros. */
static Det_ErrorType Det_LastError = {0u, 0u, 0u, 0u, FALSE};

/** @brief Current system tick, updated by Det_SetCurrentTick(). */
static uint32 Det_CurrentTick = 0u;

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void Det_Init(void)
{
    Det_LastError.moduleId   = 0u;
    Det_LastError.instanceId = 0u;
    Det_LastError.apiId      = 0u;
    Det_LastError.errorCode  = 0u;
    Det_LastError.isSet      = FALSE;
}

void Det_ReportError(uint16 moduleId, uint8 instanceId, uint8 apiId, uint8 errorCode)
{
    Det_LastError.moduleId   = moduleId;
    Det_LastError.instanceId = instanceId;
    Det_LastError.apiId      = apiId;
    Det_LastError.errorCode  = errorCode;
    Det_LastError.isSet      = TRUE;

    Demo_Log("DET", "ModuleId=0x%04X ApiId=0x%02X ErrorCode=0x%02X",
             (unsigned int)moduleId, (unsigned int)apiId, (unsigned int)errorCode);
}

void Det_GetLastError(Det_ErrorType *errorPtr)
{
    if (errorPtr != NULL)
    {
        *errorPtr = Det_LastError;
    }
}

void Det_Clear(void)
{
    Det_LastError.moduleId   = 0u;
    Det_LastError.instanceId = 0u;
    Det_LastError.apiId      = 0u;
    Det_LastError.errorCode  = 0u;
    Det_LastError.isSet      = FALSE;
}

boolean Det_HasError(void)
{
    return Det_LastError.isSet;
}

void Det_SetCurrentTick(uint32 tick)
{
    Det_CurrentTick = tick;
    (void)Det_CurrentTick; /* suppress unused warning */
}
