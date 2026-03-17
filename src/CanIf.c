/**
 * @file CanIf.c
 * @brief CAN Interface (CanIf) module implementation.
 *
 * Manages an internal TX buffer for pending CAN frames, validates all
 * incoming API calls via DET, logs activity through Demo_Log, and
 * forwards RX indications to the PduR layer.
 */

#include <string.h>

#include "CanIf.h"
#include "PduR.h"
#include "Det.h"
#include "Demo_Log.h"
#include "Demo_Types.h"
#include "Demo_Cfg.h"

/* -------------------------------------------------------------------------
 * Internal types
 * ------------------------------------------------------------------------- */

/**
 * @brief Single TX buffer entry.
 */
typedef struct {
    uint8   data[CANIF_PDU_MAX_LENGTH]; /**< Buffered SDU payload bytes.     */
    uint16  length;                     /**< Number of valid bytes in data[]. */
    boolean pending;                    /**< TRUE while confirmation is due.  */
} CanIf_TxBufferEntryType;

/* -------------------------------------------------------------------------
 * Module-private state
 * ------------------------------------------------------------------------- */

/** @brief TX buffer — one slot per configured TX PDU. */
static CanIf_TxBufferEntryType CanIf_TxBuffer[CANIF_NUM_TX_PDUS];

/** @brief Initialisation flag. */
static boolean CanIf_Initialized = FALSE;

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void CanIf_Init(const CanIf_ConfigType *configPtr)
{
    (void)configPtr;
    (void)memset(CanIf_TxBuffer, 0, sizeof(CanIf_TxBuffer));
    CanIf_Initialized = TRUE;
}

Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *pduInfoPtr)
{
    uint16 length;
    uint8 *data;

    if (CanIf_Initialized == FALSE)
    {
        Det_ReportError(CANIF_MODULE_ID, 0u, 0x01u, DET_E_UNINIT);
        return E_NOT_OK;
    }
    if (pduInfoPtr == NULL)
    {
        Det_ReportError(CANIF_MODULE_ID, 0u, 0x01u, DET_E_PARAM_POINTER);
        return E_NOT_OK;
    }
    if (txPduId >= (PduIdType)CANIF_NUM_TX_PDUS)
    {
        Det_ReportError(CANIF_MODULE_ID, 0u, 0x01u, DET_E_INVALID_PDU_ID);
        return E_NOT_OK;
    }

    /* Clamp payload to buffer size */
    length = (pduInfoPtr->SduLength < (uint16)CANIF_PDU_MAX_LENGTH)
             ? pduInfoPtr->SduLength
             : (uint16)CANIF_PDU_MAX_LENGTH;

    (void)memset(CanIf_TxBuffer[txPduId].data, 0, CANIF_PDU_MAX_LENGTH);
    if ((pduInfoPtr->SduDataPtr != NULL) && (length > 0u))
    {
        (void)memcpy(CanIf_TxBuffer[txPduId].data, pduInfoPtr->SduDataPtr, length);
    }

    CanIf_TxBuffer[txPduId].length  = length;
    CanIf_TxBuffer[txPduId].pending = TRUE;

    data = CanIf_TxBuffer[txPduId].data;
    Demo_Log("CANIF",
             "Transmit PduId=%u DLC=%u Data=%02X %02X %02X %02X %02X %02X %02X %02X",
             (unsigned int)txPduId,
             (unsigned int)length,
             (unsigned int)data[0], (unsigned int)data[1],
             (unsigned int)data[2], (unsigned int)data[3],
             (unsigned int)data[4], (unsigned int)data[5],
             (unsigned int)data[6], (unsigned int)data[7]);

    return E_OK;
}

void CanIf_MainFunction(void)
{
    PduIdType i;

    for (i = 0u; i < (PduIdType)CANIF_NUM_TX_PDUS; i++)
    {
        if (CanIf_TxBuffer[i].pending == TRUE)
        {
            Demo_Log("CANIF", "TxConfirmation PduId=%u", (unsigned int)i);
            PduR_CanIfTxConfirmation(i, E_OK);
            CanIf_TxBuffer[i].pending = FALSE;
        }
    }
}

void CanIf_RxIndication(PduIdType rxPduId, const PduInfoType *pduInfoPtr)
{
    uint16 length;
    const uint8 *data;

    if (CanIf_Initialized == FALSE)
    {
        Det_ReportError(CANIF_MODULE_ID, 0u, 0x02u, DET_E_UNINIT);
        return;
    }
    if (pduInfoPtr == NULL)
    {
        Det_ReportError(CANIF_MODULE_ID, 0u, 0x02u, DET_E_PARAM_POINTER);
        return;
    }
    if (rxPduId >= (PduIdType)CANIF_NUM_RX_PDUS)
    {
        Det_ReportError(CANIF_MODULE_ID, 0u, 0x02u, DET_E_INVALID_PDU_ID);
        return;
    }

    length = (pduInfoPtr->SduLength < (uint16)CANIF_PDU_MAX_LENGTH)
             ? pduInfoPtr->SduLength
             : (uint16)CANIF_PDU_MAX_LENGTH;

    data = pduInfoPtr->SduDataPtr;

    Demo_Log("CANIF",
             "RxIndication PduId=%u DLC=%u Data=%02X %02X %02X %02X %02X %02X %02X %02X",
             (unsigned int)rxPduId,
             (unsigned int)length,
             (unsigned int)data[0], (unsigned int)data[1],
             (unsigned int)data[2], (unsigned int)data[3],
             (unsigned int)data[4], (unsigned int)data[5],
             (unsigned int)data[6], (unsigned int)data[7]);

    PduR_CanIfRxIndication(rxPduId, pduInfoPtr);
}
