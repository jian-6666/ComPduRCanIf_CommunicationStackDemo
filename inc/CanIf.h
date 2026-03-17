/**
 * @file CanIf.h
 * @brief CAN Interface (CanIf) module interface.
 *
 * Provides the API for initialising the CAN Interface layer, transmitting
 * PDUs down to the CAN bus, receiving PDU indications from the bus, and
 * running the periodic main function that confirms pending transmissions.
 */

#ifndef CANIF_H
#define CANIF_H

#include "Std_Types.h"
#include "CanIf_Cfg.h"

/**
 * @brief CanIf static configuration structure.
 */
typedef struct {
    uint8 maxPduLength; /**< Maximum number of bytes per PDU frame. */
} CanIf_ConfigType;

/**
 * @brief Initialise the CanIf module.
 * @param configPtr  Pointer to the CanIf static configuration.
 */
void CanIf_Init(const CanIf_ConfigType *configPtr);

/**
 * @brief Request transmission of a PDU via the CAN bus.
 * @param txPduId     TX PDU identifier (< CANIF_NUM_TX_PDUS).
 * @param pduInfoPtr  PDU data pointer and length.
 * @return E_OK on success, E_NOT_OK on DET error.
 */
Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *pduInfoPtr);

/**
 * @brief Indicate reception of a PDU from the CAN bus.
 * @param rxPduId     RX PDU identifier (< CANIF_NUM_RX_PDUS).
 * @param pduInfoPtr  Received PDU data pointer and length.
 */
void CanIf_RxIndication(PduIdType rxPduId, const PduInfoType *pduInfoPtr);

/**
 * @brief CanIf periodic main function.
 *
 * Processes pending TX confirmations and forwards them to PduR.
 * Must be called cyclically from the main scheduling loop.
 */
void CanIf_MainFunction(void);

#endif /* CANIF_H */
