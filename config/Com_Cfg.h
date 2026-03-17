/**
 * @file Com_Cfg.h
 * @brief COM layer configuration constants.
 *
 * Defines PDU counts, signal counts, PDU IDs, signal IDs, timing
 * thresholds, and sentinel values for the COM layer of the
 * ComPduRCanIf communication stack demo.
 */

#ifndef COM_CFG_H
#define COM_CFG_H

#include "Platform_Types.h"

/* --------------------------------------------------------------------------
 * PDU and signal counts
 * -------------------------------------------------------------------------- */

/** @brief Number of TX PDUs managed by COM. */
#define COM_NUM_TX_PDUS   (2u)

/** @brief Number of RX PDUs managed by COM. */
#define COM_NUM_RX_PDUS   (1u)

/** @brief Total number of signals (TX + RX) managed by COM. */
#define COM_NUM_SIGNALS   (5u)

/** @brief Maximum payload length of a COM PDU in bytes. */
#define COM_PDU_MAX_LENGTH  (8u)

/* --------------------------------------------------------------------------
 * PDU IDs
 * -------------------------------------------------------------------------- */

/** @brief COM TX PDU 01 ID — carries VehicleSpeed and EngineSpeed (periodic). */
#define COM_TXPDU_01_ID   (0u)

/** @brief COM TX PDU 02 ID — carries EventSignal (event-triggered). */
#define COM_TXPDU_02_ID   (1u)

/** @brief COM RX PDU 01 ID — carries DoorState and Temperature. */
#define COM_RXPDU_01_ID   (0u)

/* --------------------------------------------------------------------------
 * Signal IDs
 * -------------------------------------------------------------------------- */

/** @brief Signal ID for VehicleSpeed (uint16, bytes 0-1 of TxPdu_01). */
#define COM_SIGNAL_VEHICLE_SPEED  (0u)

/** @brief Signal ID for EngineSpeed (uint16, bytes 2-3 of TxPdu_01). */
#define COM_SIGNAL_ENGINE_SPEED   (1u)

/** @brief Signal ID for EventSignal (uint8, byte 0 of TxPdu_02). */
#define COM_SIGNAL_EVENT_SIGNAL   (2u)

/** @brief Signal ID for DoorState (uint8, byte 0 of RxPdu_01). */
#define COM_SIGNAL_DOOR_STATE     (3u)

/** @brief Signal ID for Temperature (uint8, byte 1 of RxPdu_01). */
#define COM_SIGNAL_TEMPERATURE    (4u)

/* --------------------------------------------------------------------------
 * Timing configuration
 * -------------------------------------------------------------------------- */

/** @brief Number of ticks between periodic transmissions of TxPdu_01. */
#define COM_TXPDU_01_PERIOD         (100u)

/** @brief Number of ticks without RX before a timeout is declared for RxPdu_01. */
#define COM_RXPDU_TIMEOUT_THRESHOLD (300u)

/* --------------------------------------------------------------------------
 * Sentinel values
 * -------------------------------------------------------------------------- */

/** @brief Sentinel value indicating an invalid or unassigned signal ID. */
#define COM_INVALID_SIGNAL_ID  (0xFFu)

/** @brief Sentinel value indicating an invalid or unassigned PDU ID. */
#define COM_INVALID_PDU_ID     (0xFFFFu)

#endif /* COM_CFG_H */
