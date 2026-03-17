/**
 * @file test_timeout.c
 * @brief RX timeout detection tests.
 *
 * Verifies that the timeout fires after 300 ticks without RxIndication,
 * and that a new RxIndication resets the timeout counter.
 */

#include <stdio.h>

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

int Test_Timeout(void)
{
    int failures = 0;

    /* --- Test 1: No timeout before 300 ticks --- */
    Init_Stack();
    {
        uint32 tick;
        Det_Clear();
        for (tick = 1u; tick <= 300u; tick++)
        {
            Demo_SetTick(tick);
            Com_MainFunctionRx();
        }
        /* At exactly 300 ticks the counter == threshold, timeout fires when counter > threshold */
        /* So at tick 300 counter == 300 == threshold, no timeout yet */
        TEST_ASSERT(Det_HasError() == FALSE, "Timeout: no DET error at exactly 300 ticks");
    }

    /* --- Test 2: Timeout fires after 301 ticks --- */
    Init_Stack();
    {
        uint32 tick;
        Det_Clear();
        for (tick = 1u; tick <= 301u; tick++)
        {
            Demo_SetTick(tick);
            Com_MainFunctionRx();
        }
        TEST_ASSERT(Det_HasError() == TRUE, "Timeout: DET error fires at tick 301");
        {
            Det_ErrorType err;
            Det_GetLastError(&err);
            TEST_ASSERT(err.errorCode == DET_E_TIMEOUT, "Timeout: error code is DET_E_TIMEOUT");
        }
    }

    /* --- Test 3: Timeout fires only once per period (not on every subsequent tick) --- */
    Init_Stack();
    {
        uint32 tick;
        int timeoutCount = 0;
        Det_ErrorType err;

        for (tick = 1u; tick <= 350u; tick++)
        {
            Demo_SetTick(tick);
            Det_Clear();
            Com_MainFunctionRx();
            Det_GetLastError(&err);
            if (err.isSet == TRUE && err.errorCode == DET_E_TIMEOUT)
            {
                timeoutCount++;
            }
        }
        /* Timeout active flag prevents repeated fires — should fire exactly once */
        TEST_ASSERT(timeoutCount == 1, "Timeout: fires exactly once over 350 ticks");
    }

    /* --- Test 4: RxIndication resets timeout counter --- */
    Init_Stack();
    {
        uint32 tick;
        uint8 rxData[8] = { 0x01u, 0x14u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
        PduInfoType pdu = { rxData, 8u };

        /* Run 200 ticks without RX */
        for (tick = 1u; tick <= 200u; tick++)
        {
            Demo_SetTick(tick);
            Com_MainFunctionRx();
        }

        /* Inject RX — resets counter */
        Demo_SetTick(200u);
        CanIf_RxIndication(CANIF_RXPDU_01_ID, &pdu);
        Det_Clear();

        /* Run another 300 ticks — should NOT timeout (counter was reset) */
        for (tick = 201u; tick <= 500u; tick++)
        {
            Demo_SetTick(tick);
            Com_MainFunctionRx();
        }
        TEST_ASSERT(Det_HasError() == FALSE, "Timeout: counter reset by RxIndication, no timeout in next 300 ticks");
    }

    return failures;
}
