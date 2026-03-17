/**
 * @file Com.c
 * @brief COM (Communication) module implementation.
 *
 * Implements signal packing/unpacking, periodic and event-triggered TX
 * scheduling, RX timeout monitoring, and TX/RX confirmation handling.
 */

#include <string.h>

#include "Com.h"
#include "PduR.h"
#include "Det.h"
#include "Demo_Log.h"
#include "Demo_Types.h"
#include "Com_Cfg.h"

/* -------------------------------------------------------------------------
 * Module-private state
 * ------------------------------------------------------------------------- */

/** @brief Pointer to the active configuration. */
static const Com_ConfigType *Com_Config = NULL;

/** @brief Initialisation flag. */
static boolean Com_Initialized = FALSE;

/** @brief TX PDU payload buffers — one per TX PDU. */
static uint8 Com_TxPduBuffer[COM_NUM_TX_PDUS][COM_PDU_MAX_LENGTH];

/** @brief TX pending flags — set when a signal is updated for event PDUs. */
static boolean Com_TxPendingFlag[COM_NUM_TX_PDUS];

/** @brief TX confirmation flags — set when TxConfirmation is received. */
static boolean Com_TxConfirmFlag[COM_NUM_TX_PDUS];

/** @brief TX period counters — incremented each tick. */
static uint16 Com_TxCounter[COM_NUM_TX_PDUS];

/** @brief RX PDU payload buffers — one per RX PDU. */
static uint8 Com_RxPduBuffer[COM_NUM_RX_PDUS][COM_PDU_MAX_LENGTH];

/** @brief RX timeout counters — incremented each tick, reset on RxIndication. */
static uint16 Com_RxTimeoutCounter[COM_NUM_RX_PDUS];

/** @brief RX timeout active flags — prevents repeated timeout logs per period. */
static boolean Com_RxTimeoutActive[COM_NUM_RX_PDUS];

/* -------------------------------------------------------------------------
 * Public API — Init
 * ------------------------------------------------------------------------- */

void Com_Init(const Com_ConfigType *configPtr)
{
    (void)memset(Com_TxPduBuffer,      0, sizeof(Com_TxPduBuffer));
    (void)memset(Com_TxPendingFlag,    0, sizeof(Com_TxPendingFlag));
    (void)memset(Com_TxConfirmFlag,    0, sizeof(Com_TxConfirmFlag));
    (void)memset(Com_TxCounter,        0, sizeof(Com_TxCounter));
    (void)memset(Com_RxPduBuffer,      0, sizeof(Com_RxPduBuffer));
    (void)memset(Com_RxTimeoutCounter, 0, sizeof(Com_RxTimeoutCounter));
    (void)memset(Com_RxTimeoutActive,  0, sizeof(Com_RxTimeoutActive));

    Com_Config      = configPtr;
    Com_Initialized = TRUE;
}

/* -------------------------------------------------------------------------
 * Public API — Signal access
 * ------------------------------------------------------------------------- */

Std_ReturnType Com_SendSignal(uint8 signalId, const void *signalDataPtr)
{
    const Com_SignalConfigType *sig;
    PduIdType pduId;

    if (Com_Initialized == FALSE)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x01u, DET_E_UNINIT);
        return E_NOT_OK;
    }
    if (signalDataPtr == NULL)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x01u, DET_E_PARAM_POINTER);
        return E_NOT_OK;
    }
    if ((Com_Config == NULL) || (signalId >= Com_Config->numSignals))
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x01u, DET_E_INVALID_PDU_ID);
        return E_NOT_OK;
    }

    sig   = &Com_Config->signalConfig[signalId];
    pduId = sig->pduId;

    if ((sig->isTx == FALSE) || (pduId >= (PduIdType)COM_NUM_TX_PDUS))
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x01u, DET_E_INVALID_PDU_ID);
        return E_NOT_OK;
    }

    /* Pack signal bytes into TX PDU buffer at configured offset */
    (void)memcpy(&Com_TxPduBuffer[pduId][sig->byteOffset], signalDataPtr, sig->byteLength);

    /* For event-triggered PDUs (period == 0), set the pending flag */
    if (Com_Config->txPduConfig[pduId].period == 0u)
    {
        Com_TxPendingFlag[pduId] = TRUE;
    }

    Demo_Log("COM", "SendSignal SignalId=%u PduId=%u Offset=%u Len=%u",
             (unsigned int)signalId, (unsigned int)pduId,
             (unsigned int)sig->byteOffset, (unsigned int)sig->byteLength);

    return E_OK;
}

Std_ReturnType Com_ReceiveSignal(uint8 signalId, void *signalDataPtr)
{
    const Com_SignalConfigType *sig;
    PduIdType pduId;

    if (Com_Initialized == FALSE)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x02u, DET_E_UNINIT);
        return E_NOT_OK;
    }
    if (signalDataPtr == NULL)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x02u, DET_E_PARAM_POINTER);
        return E_NOT_OK;
    }
    if ((Com_Config == NULL) || (signalId >= Com_Config->numSignals))
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x02u, DET_E_INVALID_PDU_ID);
        return E_NOT_OK;
    }

    sig   = &Com_Config->signalConfig[signalId];
    pduId = sig->pduId;

    if ((sig->isTx == TRUE) || (pduId >= (PduIdType)COM_NUM_RX_PDUS))
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x02u, DET_E_INVALID_PDU_ID);
        return E_NOT_OK;
    }

    /* Extract signal bytes from RX PDU buffer */
    (void)memcpy(signalDataPtr, &Com_RxPduBuffer[pduId][sig->byteOffset], sig->byteLength);

    return E_OK;
}

/* -------------------------------------------------------------------------
 * Public API — TX scheduling
 * ------------------------------------------------------------------------- */

void Com_MainFunctionTx(void)
{
    PduIdType i;
    PduInfoType pduInfo;

    if (Com_Initialized == FALSE)
    {
        return;
    }

    for (i = 0u; i < (PduIdType)COM_NUM_TX_PDUS; i++)
    {
        uint16 period = Com_Config->txPduConfig[i].period;

        if (period > 0u)
        {
            /* Periodic PDU */
            Com_TxCounter[i]++;
            if (Com_TxCounter[i] >= period)
            {
                Com_TxCounter[i] = 0u;

                pduInfo.SduDataPtr = Com_TxPduBuffer[i];
                pduInfo.SduLength  = (uint16)Com_Config->txPduConfig[i].length;

                Demo_Log("COM", "Periodic TX PduId=%u", (unsigned int)i);
                (void)PduR_ComTransmit(i, &pduInfo);
            }
        }
        else
        {
            /* Event-triggered PDU */
            if (Com_TxPendingFlag[i] == TRUE)
            {
                Com_TxPendingFlag[i] = FALSE;

                pduInfo.SduDataPtr = Com_TxPduBuffer[i];
                pduInfo.SduLength  = (uint16)Com_Config->txPduConfig[i].length;

                Demo_Log("COM", "Event TX PduId=%u", (unsigned int)i);
                (void)PduR_ComTransmit(i, &pduInfo);
            }
        }
    }
}

/* -------------------------------------------------------------------------
 * Public API — RX timeout monitoring
 * ------------------------------------------------------------------------- */

void Com_MainFunctionRx(void)
{
    PduIdType i;

    if (Com_Initialized == FALSE)
    {
        return;
    }

    for (i = 0u; i < (PduIdType)COM_NUM_RX_PDUS; i++)
    {
        uint16 threshold = Com_Config->rxPduConfig[i].timeoutThreshold;

        if (threshold == 0u)
        {
            continue; /* timeout monitoring disabled for this PDU */
        }

        Com_RxTimeoutCounter[i]++;

        if ((Com_RxTimeoutCounter[i] > threshold) && (Com_RxTimeoutActive[i] == FALSE))
        {
            Com_RxTimeoutActive[i] = TRUE;

            Demo_Log("COM", "Timeout detected for RxPduId=%u (counter=%u threshold=%u)",
                     (unsigned int)i,
                     (unsigned int)Com_RxTimeoutCounter[i],
                     (unsigned int)threshold);

            Det_ReportError(COM_MODULE_ID, 0u, 0x03u, DET_E_TIMEOUT);

            /* Reset RX signal values to init value (0) */
            (void)memset(Com_RxPduBuffer[i], 0, COM_PDU_MAX_LENGTH);
        }
    }
}

/* -------------------------------------------------------------------------
 * Public API — Indication and confirmation callbacks
 * ------------------------------------------------------------------------- */

void Com_RxIndication(PduIdType rxPduId, const PduInfoType *pduInfoPtr)
{
    uint16 length;

    if (Com_Initialized == FALSE)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x04u, DET_E_UNINIT);
        return;
    }
    if (pduInfoPtr == NULL)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x04u, DET_E_PARAM_POINTER);
        return;
    }
    if (rxPduId >= (PduIdType)COM_NUM_RX_PDUS)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x04u, DET_E_INVALID_PDU_ID);
        return;
    }

    length = (pduInfoPtr->SduLength < (uint16)COM_PDU_MAX_LENGTH)
             ? pduInfoPtr->SduLength
             : (uint16)COM_PDU_MAX_LENGTH;

    if ((pduInfoPtr->SduDataPtr != NULL) && (length > 0u))
    {
        (void)memcpy(Com_RxPduBuffer[rxPduId], pduInfoPtr->SduDataPtr, length);
    }

    /* Reset timeout counter and clear active flag */
    Com_RxTimeoutCounter[rxPduId] = 0u;
    Com_RxTimeoutActive[rxPduId]  = FALSE;

    Demo_Log("COM", "RxIndication PduId=%u DLC=%u", (unsigned int)rxPduId, (unsigned int)length);
}

void Com_TxConfirmation(PduIdType txPduId, Std_ReturnType result)
{
    if (txPduId >= (PduIdType)COM_NUM_TX_PDUS)
    {
        Det_ReportError(COM_MODULE_ID, 0u, 0x05u, DET_E_INVALID_PDU_ID);
        return;
    }

    /* Clear pending flag regardless of result to avoid stuck state */
    Com_TxPendingFlag[txPduId] = FALSE;
    Com_TxConfirmFlag[txPduId] = TRUE;

    if (result == E_OK)
    {
        Demo_Log("COM", "TxConfirmation PduId=%u OK", (unsigned int)txPduId);
    }
    else
    {
        Demo_Log("COM", "TxConfirmation PduId=%u FAILED", (unsigned int)txPduId);
    }
}
