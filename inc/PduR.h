/**
 * @file PduR.h
 * @brief PDU Router (PduR) module interface.
 *
 * Routes PDUs between the COM layer and the CanIf layer using a static
 * compile-time routing table. Decouples COM from CanIf so neither layer
 * needs to know the other's PDU ID space.
 */

#ifndef PDUR_H
#define PDUR_H

#include "Std_Types.h"
#include "PduR_Cfg.h"

/* -------------------------------------------------------------------------
 * Routing table entry type
 * ------------------------------------------------------------------------- */

/**
 * @brief A single entry in the PduR routing table.
 */
typedef struct {
    PduIdType srcPduId;  /**< Source PDU ID (COM side for TX, CanIf side for RX). */
    PduIdType destPduId; /**< Destination PDU ID (CanIf side for TX, COM side for RX). */
} PduR_RoutingTableEntryType;

/**
 * @brief PduR static configuration structure.
 *
 * Holds pointers to the TX and RX routing tables and their sizes.
 */
typedef struct {
    const PduR_RoutingTableEntryType *txTable;    /**< COM→CanIf TX routing table. */
    uint8                             txTableSize; /**< Number of TX routing entries. */
    const PduR_RoutingTableEntryType *rxTable;    /**< CanIf→COM RX routing table. */
    uint8                             rxTableSize; /**< Number of RX routing entries. */
} PduR_ConfigType;

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

/**
 * @brief Initialise the PduR module.
 * @param configPtr  Pointer to the PduR static configuration.
 */
void PduR_Init(const PduR_ConfigType *configPtr);

/**
 * @brief Route a TX PDU from COM down to CanIf.
 *
 * Looks up the TX routing table for the given COM PDU ID and calls
 * CanIf_Transmit() with the mapped CanIf PDU ID.
 *
 * @param comPduId    COM-layer TX PDU identifier.
 * @param pduInfoPtr  PDU data pointer and length.
 * @return E_OK on success, E_NOT_OK if routing fails or CanIf rejects.
 */
Std_ReturnType PduR_ComTransmit(PduIdType comPduId, const PduInfoType *pduInfoPtr);

/**
 * @brief Forward an RX indication from CanIf up to COM.
 *
 * Looks up the RX routing table for the given CanIf PDU ID and calls
 * Com_RxIndication() with the mapped COM PDU ID.
 *
 * @param canIfPduId  CanIf-layer RX PDU identifier.
 * @param pduInfoPtr  Received PDU data pointer and length.
 */
void PduR_CanIfRxIndication(PduIdType canIfPduId, const PduInfoType *pduInfoPtr);

/**
 * @brief Forward a TX confirmation from CanIf up to COM.
 *
 * Looks up the TX routing table for the given CanIf PDU ID and calls
 * Com_TxConfirmation() with the mapped COM PDU ID.
 *
 * @param canIfPduId  CanIf-layer TX PDU identifier that was confirmed.
 * @param result      E_OK if transmission succeeded, E_NOT_OK otherwise.
 */
void PduR_CanIfTxConfirmation(PduIdType canIfPduId, Std_ReturnType result);

#endif /* PDUR_H */
