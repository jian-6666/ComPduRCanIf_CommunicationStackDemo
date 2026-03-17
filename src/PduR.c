/**
 * @file PduR.c
 * @brief PDU Router (PduR) module implementation.
 *
 * Implements static compile-time routing tables for TX (COM→CanIf) and
 * RX (CanIf→COM) paths. All routing lookups are O(n) linear scans over
 * small tables — appropriate for a demo with 2 TX and 1 RX route.
 */

#include "PduR.h"
#include "CanIf.h"
#include "Com.h"
#include "Det.h"
#include "Demo_Log.h"
#include "Demo_Types.h"
#include "Com_Cfg.h"
#include "CanIf_Cfg.h"

/* -------------------------------------------------------------------------
 * Module-private state
 * ------------------------------------------------------------------------- */

/** @brief Pointer to the active configuration, set by PduR_Init(). */
static const PduR_ConfigType *PduR_Config = NULL;

/** @brief Initialisation flag. */
static boolean PduR_Initialized = FALSE;

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void PduR_Init(const PduR_ConfigType *configPtr)
{
    PduR_Config      = configPtr;
    PduR_Initialized = TRUE;
}

Std_ReturnType PduR_ComTransmit(PduIdType comPduId, const PduInfoType *pduInfoPtr)
{
    uint8 i;
    PduIdType destPduId = (PduIdType)PDUR_INVALID_PDU_ID;

    if (PduR_Initialized == FALSE)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x01u, DET_E_UNINIT);
        return E_NOT_OK;
    }
    if (pduInfoPtr == NULL)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x01u, DET_E_PARAM_POINTER);
        return E_NOT_OK;
    }
    if (PduR_Config == NULL)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x01u, DET_E_UNINIT);
        return E_NOT_OK;
    }

    /* Look up TX routing table */
    for (i = 0u; i < PduR_Config->txTableSize; i++)
    {
        if (PduR_Config->txTable[i].srcPduId == comPduId)
        {
            destPduId = PduR_Config->txTable[i].destPduId;
            break;
        }
    }

    if (destPduId == (PduIdType)PDUR_INVALID_PDU_ID)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x01u, DET_E_INVALID_PDU_ID);
        return E_NOT_OK;
    }

    Demo_Log("PDUR", "Route TX ComPduId=%u -> CanIfPduId=%u",
             (unsigned int)comPduId, (unsigned int)destPduId);

    return CanIf_Transmit(destPduId, pduInfoPtr);
}

void PduR_CanIfRxIndication(PduIdType canIfPduId, const PduInfoType *pduInfoPtr)
{
    uint8 i;
    PduIdType destPduId = (PduIdType)PDUR_INVALID_PDU_ID;

    if (PduR_Initialized == FALSE)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x02u, DET_E_UNINIT);
        return;
    }
    if (pduInfoPtr == NULL)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x02u, DET_E_PARAM_POINTER);
        return;
    }
    if (PduR_Config == NULL)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x02u, DET_E_UNINIT);
        return;
    }

    /* Look up RX routing table */
    for (i = 0u; i < PduR_Config->rxTableSize; i++)
    {
        if (PduR_Config->rxTable[i].srcPduId == canIfPduId)
        {
            destPduId = PduR_Config->rxTable[i].destPduId;
            break;
        }
    }

    if (destPduId == (PduIdType)PDUR_INVALID_PDU_ID)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x02u, DET_E_INVALID_PDU_ID);
        return;
    }

    Demo_Log("PDUR", "Route RX CanIfPduId=%u -> ComPduId=%u",
             (unsigned int)canIfPduId, (unsigned int)destPduId);

    Com_RxIndication(destPduId, pduInfoPtr);
}

void PduR_CanIfTxConfirmation(PduIdType canIfPduId, Std_ReturnType result)
{
    uint8 i;
    PduIdType comPduId = (PduIdType)PDUR_INVALID_PDU_ID;

    if (PduR_Initialized == FALSE)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x03u, DET_E_UNINIT);
        return;
    }
    if (PduR_Config == NULL)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x03u, DET_E_UNINIT);
        return;
    }

    /* TX confirmation: CanIf PDU ID maps back to COM PDU ID via TX table */
    for (i = 0u; i < PduR_Config->txTableSize; i++)
    {
        if (PduR_Config->txTable[i].destPduId == canIfPduId)
        {
            comPduId = PduR_Config->txTable[i].srcPduId;
            break;
        }
    }

    if (comPduId == (PduIdType)PDUR_INVALID_PDU_ID)
    {
        Det_ReportError(PDUR_MODULE_ID, 0u, 0x03u, DET_E_INVALID_PDU_ID);
        return;
    }

    Demo_Log("PDUR", "TxConfirmation CanIfPduId=%u -> ComPduId=%u result=%u",
             (unsigned int)canIfPduId, (unsigned int)comPduId, (unsigned int)result);

    Com_TxConfirmation(comPduId, result);
}
