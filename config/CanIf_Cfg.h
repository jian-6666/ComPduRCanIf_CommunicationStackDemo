/**
 * @file CanIf_Cfg.h
 * @brief CanIf layer configuration constants.
 *
 * Defines PDU counts, PDU IDs, and sentinel values for the CAN Interface
 * layer of the ComPduRCanIf communication stack demo. CanIf PDU IDs map
 * 1-to-1 with the corresponding COM PDU IDs via the PduR routing table.
 */

#ifndef CANIF_CFG_H
#define CANIF_CFG_H

#include "Platform_Types.h"

/* --------------------------------------------------------------------------
 * PDU counts
 * -------------------------------------------------------------------------- */

/** @brief Number of TX PDUs managed by CanIf. */
#define CANIF_NUM_TX_PDUS  (2u)

/** @brief Number of RX PDUs managed by CanIf. */
#define CANIF_NUM_RX_PDUS  (1u)

/* --------------------------------------------------------------------------
 * TX PDU IDs (map to COM_TXPDU_xx_ID via PduR routing table)
 * -------------------------------------------------------------------------- */

/** @brief CanIf TX PDU 01 ID — maps to COM_TXPDU_01_ID. */
#define CANIF_TXPDU_01_ID  (0u)

/** @brief CanIf TX PDU 02 ID — maps to COM_TXPDU_02_ID. */
#define CANIF_TXPDU_02_ID  (1u)

/* --------------------------------------------------------------------------
 * RX PDU IDs (map to COM_RXPDU_xx_ID via PduR routing table)
 * -------------------------------------------------------------------------- */

/** @brief CanIf RX PDU 01 ID — maps to COM_RXPDU_01_ID. */
#define CANIF_RXPDU_01_ID  (0u)

/* --------------------------------------------------------------------------
 * Sentinel values
 * -------------------------------------------------------------------------- */

/** @brief Sentinel value indicating an invalid or unassigned PDU ID. */
#define CANIF_INVALID_PDU_ID  (0xFFFFu)

#endif /* CANIF_CFG_H */
