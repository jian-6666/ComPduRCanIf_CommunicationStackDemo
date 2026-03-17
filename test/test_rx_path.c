/**
 * @file test_rx_path.c
 * @brief Full RX path tests.
 *
 * Verifies: CanIf_RxIndication → PduR_CanIfRxIndication →
 *           Com_RxIndication → Com_ReceiveSignal
 */

#include <stdio.h>
#include <string.h>

#include "Platform_Types.h"
#include "Std_Types.h"
#include "Demo_Config.h"
#include "Demo_Log.h"
#include "Det.h"
#include "CanIf.h"
#include "PduR.h"
#include "Com.h"
#include "Com_Cfg.h"
#include "CanIf_Cfg.h"

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            printf("  [FAIL] %s\n", msg); \
            failures++; \
        } else { \
            printf("  [PASS] %s\n", msg); \
        } \
    } while(0)

static const CanIf_ConfigType CanIf_TestCfg = { 8u };

static void Init_Stack(void)
{
    Det_Init();
    Det_Clear();
    CanIf_Init(&CanIf_TestCfg);
    PduR_Init(&PduR_Config);
    Com_Init(&Com_Config);
    Demo_SetTick(0u);
}

int Test_RxPath(void)
{
    int failures = 0;

    /* --- Test 1: CanIf_RxIndication with valid data propagates to COM --- */
    Init_Stack();
    {
        uint8 rxData[8] = { 0x01u, 0x1Eu, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
        PduInfoType pdu = { rxData, 8u };
        uint8 doorState   = 0u;
        uint8 temperature = 0u;

        CanIf_RxIndication(CANIF_RXPDU_01_ID, &pdu);

        (void)Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE,  &doorState);
        (void)Com_ReceiveSignal(COM_SIGNAL_TEMPERATURE, &temperature);

        TEST_ASSERT(doorState   == 0x01u, "RX path: DoorState == 1 after injection");
        TEST_ASSERT(temperature == 0x1Eu, "RX path: Temperature == 30 after injection");
    }

    /* --- Test 2: No DET errors on valid RX path --- */
    Init_Stack();
    {
        uint8 rxData[8] = { 0x02u, 0x28u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
        PduInfoType pdu = { rxData, 8u };

        CanIf_RxIndication(CANIF_RXPDU_01_ID, &pdu);
        TEST_ASSERT(Det_HasError() == FALSE, "RX path: no DET error on valid injection");
    }

    /* --- Test 3: Second injection overwrites previous values --- */
    Init_Stack();
    {
        uint8 rxData1[8] = { 0x01u, 0x0Au, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
        uint8 rxData2[8] = { 0x00u, 0x32u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
        PduInfoType pdu1 = { rxData1, 8u };
        PduInfoType pdu2 = { rxData2, 8u };
        uint8 doorState   = 0u;
        uint8 temperature = 0u;

        CanIf_RxIndication(CANIF_RXPDU_01_ID, &pdu1);
        CanIf_RxIndication(CANIF_RXPDU_01_ID, &pdu2);

        (void)Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE,  &doorState);
        (void)Com_ReceiveSignal(COM_SIGNAL_TEMPERATURE, &temperature);

        TEST_ASSERT(doorState   == 0x00u, "RX path: DoorState overwritten to 0");
        TEST_ASSERT(temperature == 0x32u, "RX path: Temperature overwritten to 50");
    }

    /* --- Test 4: Com_ReceiveSignal returns E_OK for valid RX signal --- */
    Init_Stack();
    {
        uint8 rxData[8] = { 0x03u, 0x15u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
        PduInfoType pdu = { rxData, 8u };
        uint8 val = 0u;
        Std_ReturnType ret;

        CanIf_RxIndication(CANIF_RXPDU_01_ID, &pdu);
        ret = Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE, &val);
        TEST_ASSERT(ret == E_OK, "Com_ReceiveSignal returns E_OK for valid signal");
        TEST_ASSERT(val == 0x03u, "Com_ReceiveSignal returns correct DoorState value");
    }

    return failures;
}
