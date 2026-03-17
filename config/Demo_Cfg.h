/**
 * @file Demo_Cfg.h
 * @brief Top-level demo configuration constants.
 *
 * Defines tick period, scenario count, and shared PDU size limits used
 * across all layers of the ComPduRCanIf communication stack demo.
 */

#ifndef DEMO_CFG_H
#define DEMO_CFG_H

#include "Platform_Types.h"

/** @brief Simulated tick duration in milliseconds. */
#define DEMO_TICK_PERIOD_MS   (1u)

/** @brief Number of demo scenarios executed by the scheduler. */
#define DEMO_NUM_SCENARIOS    (5u)

/** @brief Maximum tick count for the longest demo scenario. */
#define DEMO_MAX_TICKS        (400u)

/** @brief Maximum payload length of a CAN frame in bytes. */
#define CANIF_PDU_MAX_LENGTH  (8u)

#endif /* DEMO_CFG_H */
