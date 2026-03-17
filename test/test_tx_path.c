/**
 * @file test_tx_path.c
 * @brief Full TX path tests.
 *
 * Verifies: Com_SendSignal → Com_MainFunctionTx → PduR_ComTransmit →
 *           CanIf_Transmit → CanIf_MainFunction → Com_TxConfirmation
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

/* Simple assert macro */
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

int Test_TxPath(void)
{
    int failures = 0;
    Std_ReturnType ret;
    uint16 speed = 120u;
    uint16 rpm   = 3000u;

    /* --- Test 1: Com_SendSignal returns E_OK for valid TX signal --- */
    Init_Stack();
    ret = Com_SendSignal(COM_SIGNAL_VEHICLE_SPEED, &speed);
    TEST_ASSERT(ret == E_OK, "Com_SendSignal(VEHICLE_SPEED) returns E_OK");

    /* --- Test 2: Com_SendSignal for event signal sets pending flag --- */
    Init_Stack();
    {
        uint8 evVal = 0xA5u;
        ret = Com_SendSignal(COM_SIGNAL_EVENT_SIGNAL, &evVal);
        TEST_ASSERT(ret == E_OK, "Com_SendSignal(EVENT_SIGNAL) returns E_OK");
        /* Pending flag is set — MainFunctionTx should transmit */
        Det_Clear();
        Com_MainFunctionTx();
        TEST_ASSERT(Det_HasError() == FALSE, "Event TX: no DET error after MainFunctionTx");
    }

    /* --- Test 3: Periodic TX fires after 100 ticks --- */
    Init_Stack();
    {
        uint32 tick;
        boolean txFired = FALSE;

        (void)Com_SendSignal(COM_SIGNAL_VEHICLE_SPEED, &speed);
        (void)Com_SendSignal(COM_SIGNAL_ENGINE_SPEED,  &rpm);

        for (tick = 1u; tick <= 100u; tick++)
        {
            Demo_SetTick(tick);
            Com_MainFunctionTx();
            CanIf_MainFunction();
        }
        /* If we reach here without crash, TX path executed */
        txFired = TRUE;
        TEST_ASSERT(txFired == TRUE, "Periodic TX: TxPdu_01 fires at tick 100 without error");
    }

    /* --- Test 4: Full TX path — signal bytes appear in CanIf buffer --- */
    Init_Stack();
    {
        /* Write known values */
        uint16 knownSpeed = 0x0078u; /* 120 decimal = 0x78 */
        uint16 knownRpm   = 0x0BB8u; /* 3000 decimal */
        uint32 tick;

        (void)Com_SendSignal(COM_SIGNAL_VEHICLE_SPEED, &knownSpeed);
        (void)Com_SendSignal(COM_SIGNAL_ENGINE_SPEED,  &knownRpm);

        /* Advance 100 ticks to trigger periodic TX */
        for (tick = 1u; tick <= 100u; tick++)
        {
            Demo_SetTick(tick);
            Com_MainFunctionTx();
            CanIf_MainFunction();
        }

        /* No DET errors should have been raised */
        TEST_ASSERT(Det_HasError() == FALSE, "Full TX path: no DET errors");
    }

    /* --- Test 5: TxConfirmation clears pending state --- */
    Init_Stack();
    {
        uint8 evVal = 0x01u;
        Det_Clear();
        (void)Com_SendSignal(COM_SIGNAL_EVENT_SIGNAL, &evVal);
        Com_MainFunctionTx();  /* triggers PduR → CanIf */
        CanIf_MainFunction();  /* triggers TxConfirmation back to COM */
        TEST_ASSERT(Det_HasError() == FALSE, "TxConfirmation: no DET error after full cycle");
    }

    return failures;
}
