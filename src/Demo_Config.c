/**
 * @file Demo_Config.c
 * @brief Static configuration tables for the communication stack demo.
 *
 * Defines all signal descriptors, TX/RX PDU descriptors, and PduR routing
 * tables. These tables are referenced by Com_Init() and PduR_Init() at
 * startup. Modifying this file is the primary way to reconfigure the demo.
 *
 * Signal layout (Intel/little-endian byte order):
 *   TxPdu_01 (8 bytes, periodic 100 ticks):
 *     Bytes 0-1: VehicleSpeed (uint16)
 *     Bytes 2-3: EngineSpeed  (uint16)
 *     Bytes 4-7: reserved (0x00)
 *
 *   TxPdu_02 (8 bytes, event-triggered):
 *     Byte  0:   EventSignal  (uint8)
 *     Bytes 1-7: reserved (0x00)
 *
 *   RxPdu_01 (8 bytes, timeout 300 ticks):
 *     Byte  0:   DoorState    (uint8)
 *     Byte  1:   Temperature  (uint8)
 *     Bytes 2-7: reserved
 */

#include "Com.h"
#include "PduR.h"
#include "Com_Cfg.h"
#include "PduR_Cfg.h"
#include "CanIf_Cfg.h"

/* -------------------------------------------------------------------------
 * COM signal configuration table
 * Order must match signal ID constants in Com_Cfg.h
 * ------------------------------------------------------------------------- */

/**
 * @brief Signal descriptor table.
 *
 * Index 0: COM_SIGNAL_VEHICLE_SPEED — uint16, bytes 0-1 of TxPdu_01
 * Index 1: COM_SIGNAL_ENGINE_SPEED  — uint16, bytes 2-3 of TxPdu_01
 * Index 2: COM_SIGNAL_EVENT_SIGNAL  — uint8,  byte  0   of TxPdu_02
 * Index 3: COM_SIGNAL_DOOR_STATE    — uint8,  byte  0   of RxPdu_01
 * Index 4: COM_SIGNAL_TEMPERATURE   — uint8,  byte  1   of RxPdu_01
 */
const Com_SignalConfigType Com_SignalConfig[COM_NUM_SIGNALS] = {
    /* signalId                    pduId              byteOffset  byteLength  isTx  */
    /* [0] VehicleSpeed */       { COM_TXPDU_01_ID,   0u,         2u,         TRUE  },
    /* [1] EngineSpeed  */       { COM_TXPDU_01_ID,   2u,         2u,         TRUE  },
    /* [2] EventSignal  */       { COM_TXPDU_02_ID,   0u,         1u,         TRUE  },
    /* [3] DoorState    */       { COM_RXPDU_01_ID,   0u,         1u,         FALSE },
    /* [4] Temperature  */       { COM_RXPDU_01_ID,   1u,         1u,         FALSE }
};

/* -------------------------------------------------------------------------
 * COM TX PDU configuration table
 * ------------------------------------------------------------------------- */

/**
 * @brief TX PDU descriptor table.
 *
 * Index 0: TxPdu_01 — 8 bytes, periodic every 100 ticks
 * Index 1: TxPdu_02 — 8 bytes, event-triggered (period = 0)
 */
const Com_TxPduConfigType Com_TxPduConfig[COM_NUM_TX_PDUS] = {
    /* length  period */
    { 8u,      100u },  /* TxPdu_01: VehicleSpeed + EngineSpeed, periodic */
    { 8u,      0u   }   /* TxPdu_02: EventSignal, event-triggered         */
};

/* -------------------------------------------------------------------------
 * COM RX PDU configuration table
 * ------------------------------------------------------------------------- */

/**
 * @brief RX PDU descriptor table.
 *
 * Index 0: RxPdu_01 — 8 bytes, timeout after 300 ticks
 */
const Com_RxPduConfigType Com_RxPduConfig[COM_NUM_RX_PDUS] = {
    /* length  timeoutThreshold */
    { 8u,      COM_RXPDU_TIMEOUT_THRESHOLD }  /* RxPdu_01: DoorState + Temperature */
};

/* -------------------------------------------------------------------------
 * COM top-level configuration
 * ------------------------------------------------------------------------- */

/** @brief Top-level COM configuration passed to Com_Init(). */
const Com_ConfigType Com_Config = {
    Com_SignalConfig,
    COM_NUM_SIGNALS,
    Com_TxPduConfig,
    COM_NUM_TX_PDUS,
    Com_RxPduConfig,
    COM_NUM_RX_PDUS
};

/* -------------------------------------------------------------------------
 * PduR routing tables
 * ------------------------------------------------------------------------- */

/**
 * @brief TX routing table: COM PDU ID → CanIf PDU ID.
 */
const PduR_RoutingTableEntryType PduR_TxRoutingTable[PDUR_NUM_TX_ROUTES] = {
    /* srcPduId (COM)    destPduId (CanIf) */
    { COM_TXPDU_01_ID,   CANIF_TXPDU_01_ID },
    { COM_TXPDU_02_ID,   CANIF_TXPDU_02_ID }
};

/**
 * @brief RX routing table: CanIf PDU ID → COM PDU ID.
 */
const PduR_RoutingTableEntryType PduR_RxRoutingTable[PDUR_NUM_RX_ROUTES] = {
    /* srcPduId (CanIf)  destPduId (COM) */
    { CANIF_RXPDU_01_ID, COM_RXPDU_01_ID }
};

/** @brief Top-level PduR configuration passed to PduR_Init(). */
const PduR_ConfigType PduR_Config = {
    PduR_TxRoutingTable,
    PDUR_NUM_TX_ROUTES,
    PduR_RxRoutingTable,
    PDUR_NUM_RX_ROUTES
};
