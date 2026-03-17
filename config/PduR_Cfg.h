/**
 * @file PduR_Cfg.h
 * @brief PduR layer configuration constants.
 *
 * Defines routing table sizes and sentinel values for the PDU Router
 * layer of the ComPduRCanIf communication stack demo.
 */

#ifndef PDUR_CFG_H
#define PDUR_CFG_H

#include "Platform_Types.h"

/** @brief Number of COM→CanIf TX routing entries in the PduR routing table. */
#define PDUR_NUM_TX_ROUTES   (2u)

/** @brief Number of CanIf→COM RX routing entries in the PduR routing table. */
#define PDUR_NUM_RX_ROUTES   (1u)

/** @brief Sentinel value indicating an invalid or unassigned PDU ID. */
#define PDUR_INVALID_PDU_ID  (0xFFFFu)

#endif /* PDUR_CFG_H */
