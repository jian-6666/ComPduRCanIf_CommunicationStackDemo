/**
 * @file Com.h
 * @brief COM (Communication) module interface.
 *
 * Manages signal packing/unpacking, I-PDU TX scheduling (periodic and
 * event-triggered), RX timeout monitoring, and TX confirmation handling.
 * The Application layer accesses signals exclusively through this API.
 */

#ifndef COM_H
#define COM_H

#include "Std_Types.h"
#include "Com_Cfg.h"

/* -------------------------------------------------------------------------
 * Configuration struct types
 * ------------------------------------------------------------------------- */

/**
 * @brief Descriptor for a single signal mapped to a PDU.
 */
typedef struct {
    PduIdType pduId;      /**< PDU that owns this signal.                    */
    uint8     byteOffset; /**< Byte offset of the signal within the PDU.     */
    uint8     byteLength; /**< Signal width in bytes (1 = uint8, 2 = uint16).*/
    boolean   isTx;       /**< TRUE for TX signals, FALSE for RX signals.    */
} Com_SignalConfigType;

/**
 * @brief Descriptor for a TX I-PDU.
 */
typedef struct {
    uint8  length; /**< PDU payload length in bytes.                         */
    uint16 period; /**< TX period in ticks; 0 = event-triggered.             */
} Com_TxPduConfigType;

/**
 * @brief Descriptor for an RX I-PDU.
 */
typedef struct {
    uint8  length;            /**< PDU payload length in bytes.              */
    uint16 timeoutThreshold;  /**< Ticks without RX before timeout fires.    */
} Com_RxPduConfigType;

/**
 * @brief Top-level COM configuration structure.
 *
 * Passed to Com_Init() to configure all signals and PDUs.
 */
typedef struct {
    const Com_SignalConfigType *signalConfig;   /**< Signal descriptor table.  */
    uint8                       numSignals;     /**< Number of signal entries.  */
    const Com_TxPduConfigType  *txPduConfig;   /**< TX PDU descriptor table.   */
    uint8                       numTxPdus;     /**< Number of TX PDU entries.  */
    const Com_RxPduConfigType  *rxPduConfig;   /**< RX PDU descriptor table.   */
    uint8                       numRxPdus;     /**< Number of RX PDU entries.  */
} Com_ConfigType;

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

/**
 * @brief Initialise the COM module.
 *
 * Zeros all signal buffers, PDU buffers, and state flags.
 * Must be called before any other COM API.
 *
 * @param configPtr  Pointer to the COM static configuration.
 */
void Com_Init(const Com_ConfigType *configPtr);

/**
 * @brief Write a signal value into the COM TX buffer.
 *
 * Packs the signal bytes into the owning I-PDU buffer at the configured
 * byte offset. For event-triggered PDUs, sets the TX pending flag.
 *
 * @param signalId       Signal identifier (< COM_NUM_SIGNALS).
 * @param signalDataPtr  Pointer to the signal value to write.
 * @return E_OK on success, E_NOT_OK on DET error.
 */
Std_ReturnType Com_SendSignal(uint8 signalId, const void *signalDataPtr);

/**
 * @brief Read the latest received signal value from the COM RX buffer.
 *
 * @param signalId       Signal identifier (< COM_NUM_SIGNALS).
 * @param signalDataPtr  Pointer to the buffer that receives the signal value.
 * @return E_OK on success, E_NOT_OK on DET error.
 */
Std_ReturnType Com_ReceiveSignal(uint8 signalId, void *signalDataPtr);

/**
 * @brief COM TX main function — call every tick.
 *
 * Manages periodic TX counters and event-triggered TX pending flags.
 * Calls PduR_ComTransmit() when a PDU is due for transmission.
 */
void Com_MainFunctionTx(void);

/**
 * @brief COM RX main function — call every tick.
 *
 * Increments RX timeout counters. Logs a timeout warning and resets
 * signal values when a counter exceeds the configured threshold.
 */
void Com_MainFunctionRx(void);

/**
 * @brief Receive a PDU indication from the PduR layer.
 *
 * Copies the received bytes into the RX PDU buffer and resets the
 * timeout counter for that PDU.
 *
 * @param rxPduId     COM-layer RX PDU identifier.
 * @param pduInfoPtr  Received PDU data pointer and length.
 */
void Com_RxIndication(PduIdType rxPduId, const PduInfoType *pduInfoPtr);

/**
 * @brief Receive a TX confirmation from the PduR layer.
 *
 * Clears the TX pending flag and sets the TX confirmation flag for the
 * specified PDU. Logs the result.
 *
 * @param txPduId  COM-layer TX PDU identifier.
 * @param result   E_OK if transmission succeeded, E_NOT_OK otherwise.
 */
void Com_TxConfirmation(PduIdType txPduId, Std_ReturnType result);

#endif /* COM_H */
