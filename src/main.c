/**
 * @file main.c
 * @brief Demo entry point — five communication stack scenarios.
 *
 * Runs five independent scenarios that exercise the full AUTOSAR-inspired
 * communication stack: Application → COM → PduR → CanIf.
 *
 * Scenario 1: Periodic TX — TxPdu_01 fires every 100 ticks
 * Scenario 2: Event TX    — TxPdu_02 fires when EventSignal is written
 * Scenario 3: RX path     — inject RxPdu_01, verify signal extraction
 * Scenario 4: RX timeout  — no RX for 310 ticks triggers timeout log
 * Scenario 5: Error handling — invalid IDs trigger DET errors
 *
 * Usage:
 *   ./ComPduRCanIf_Demo [scenario]
 *   scenario: 1-5 (default: run all)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform_Types.h"
#include "Std_Types.h"
#include "Demo_Types.h"
#include "Demo_Log.h"
#include "Demo_Config.h"
#include "Det.h"
#include "CanIf.h"
#include "PduR.h"
#include "Com.h"
#include "App.h"
#include "Com_Cfg.h"
#include "CanIf_Cfg.h"

/* -------------------------------------------------------------------------
 * Static CanIf configuration
 * ------------------------------------------------------------------------- */

static const CanIf_ConfigType CanIf_Cfg = { 8u };

/* -------------------------------------------------------------------------
 * Helper: initialise all modules
 * ------------------------------------------------------------------------- */

static void Stack_Init(void)
{
    Det_Init();
    CanIf_Init(&CanIf_Cfg);
    PduR_Init(&PduR_Config);
    Com_Init(&Com_Config);
    App_Init();
}

/* -------------------------------------------------------------------------
 * Helper: run one tick of the main scheduling loop
 * ------------------------------------------------------------------------- */

static void Stack_RunTick(uint32 tick)
{
    Demo_SetTick(tick);
    Det_SetCurrentTick(tick);
    App_MainFunction(tick);
    Com_MainFunctionTx();
    Com_MainFunctionRx();
    CanIf_MainFunction();
}

/* -------------------------------------------------------------------------
 * Scenario 1: Periodic TX Demo
 * Run 250 ticks — TxPdu_01 should fire at ticks 100 and 200.
 * ------------------------------------------------------------------------- */

static void Scenario1_PeriodicTx(void)
{
    uint32 tick;

    printf("\n========================================\n");
    printf("  Scenario 1: Periodic TX Demo\n");
    printf("  TxPdu_01 (VehicleSpeed+EngineSpeed) fires every 100 ticks\n");
    printf("========================================\n\n");

    Stack_Init();

    for (tick = 1u; tick <= 250u; tick++)
    {
        Stack_RunTick(tick);
    }

    printf("\n[Scenario 1 COMPLETE] Expected TX at ticks 100 and 200.\n");
}

/* -------------------------------------------------------------------------
 * Scenario 2: Event TX Demo
 * App writes EventSignal at tick 50 — TxPdu_02 fires immediately.
 * ------------------------------------------------------------------------- */

static void Scenario2_EventTx(void)
{
    uint32 tick;

    printf("\n========================================\n");
    printf("  Scenario 2: Event TX Demo\n");
    printf("  EventSignal written at tick 50 triggers immediate TxPdu_02\n");
    printf("========================================\n\n");

    Stack_Init();

    for (tick = 1u; tick <= 100u; tick++)
    {
        Stack_RunTick(tick);
    }

    printf("\n[Scenario 2 COMPLETE] Expected event TX at tick 50.\n");
}

/* -------------------------------------------------------------------------
 * Scenario 3: RX Path Demo
 * Inject a simulated RxPdu_01 frame at tick 10 and read back signals.
 * ------------------------------------------------------------------------- */

static void Scenario3_RxPath(void)
{
    uint32 tick;
    uint8  rxData[8]  = { 0x01u, 0x1Eu, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u };
    PduInfoType rxPdu = { rxData, 8u };
    uint8  doorState  = 0u;
    uint8  temperature = 0u;

    printf("\n========================================\n");
    printf("  Scenario 3: RX Path Demo\n");
    printf("  Inject RxPdu_01 at tick 10: DoorState=1, Temperature=30\n");
    printf("========================================\n\n");

    Stack_Init();

    for (tick = 1u; tick <= 20u; tick++)
    {
        Demo_SetTick(tick);
        Det_SetCurrentTick(tick);

        /* Inject simulated RX frame at tick 10 */
        if (tick == 10u)
        {
            Demo_Log("MAIN", "Injecting RxPdu_01 frame at tick 10");
            CanIf_RxIndication(CANIF_RXPDU_01_ID, &rxPdu);
        }

        App_MainFunction(tick);
        Com_MainFunctionTx();
        Com_MainFunctionRx();
        CanIf_MainFunction();
    }

    /* Verify signal values */
    (void)Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE,  &doorState);
    (void)Com_ReceiveSignal(COM_SIGNAL_TEMPERATURE, &temperature);

    printf("\n[Scenario 3 COMPLETE] DoorState=%u (expected 1), Temperature=%u (expected 30).\n",
           (unsigned int)doorState, (unsigned int)temperature);
}

/* -------------------------------------------------------------------------
 * Scenario 4: RX Timeout Demo
 * Run 310 ticks without injecting RxPdu_01 — timeout fires after tick 300.
 * ------------------------------------------------------------------------- */

static void Scenario4_RxTimeout(void)
{
    uint32 tick;

    printf("\n========================================\n");
    printf("  Scenario 4: RX Timeout Demo\n");
    printf("  No RX injection — timeout expected after 300 ticks\n");
    printf("========================================\n\n");

    Stack_Init();

    for (tick = 1u; tick <= 310u; tick++)
    {
        Stack_RunTick(tick);
    }

    printf("\n[Scenario 4 COMPLETE] Expected timeout log at tick 301.\n");
}

/* -------------------------------------------------------------------------
 * Scenario 5: Invalid ID Error Handling Demo
 * Call APIs with out-of-range IDs — DET errors should be recorded.
 * ------------------------------------------------------------------------- */

static void Scenario5_InvalidId(void)
{
    Std_ReturnType ret;
    Det_ErrorType  err;
    uint8          dummyData[8] = {0u};
    PduInfoType    dummyPdu     = { dummyData, 8u };

    printf("\n========================================\n");
    printf("  Scenario 5: Invalid ID Error Handling Demo\n");
    printf("  Passing invalid IDs to COM, PduR, CanIf APIs\n");
    printf("========================================\n\n");

    Stack_Init();
    Demo_SetTick(0u);

    /* --- Test 1: Com_SendSignal with invalid signal ID --- */
    Det_Clear();
    ret = Com_SendSignal(0xFFu, dummyData);
    Det_GetLastError(&err);
    printf("[Test 1] Com_SendSignal(0xFF): ret=%u, DET isSet=%u, errorCode=0x%02X\n",
           (unsigned int)ret, (unsigned int)err.isSet, (unsigned int)err.errorCode);

    /* --- Test 2: Com_ReceiveSignal with NULL pointer --- */
    Det_Clear();
    ret = Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE, NULL);
    Det_GetLastError(&err);
    printf("[Test 2] Com_ReceiveSignal(NULL): ret=%u, DET isSet=%u, errorCode=0x%02X\n",
           (unsigned int)ret, (unsigned int)err.isSet, (unsigned int)err.errorCode);

    /* --- Test 3: PduR_ComTransmit with unmapped PDU ID --- */
    Det_Clear();
    ret = PduR_ComTransmit(0xFEu, &dummyPdu);
    Det_GetLastError(&err);
    printf("[Test 3] PduR_ComTransmit(0xFE): ret=%u, DET isSet=%u, errorCode=0x%02X\n",
           (unsigned int)ret, (unsigned int)err.isSet, (unsigned int)err.errorCode);

    /* --- Test 4: CanIf_Transmit with invalid PDU ID --- */
    Det_Clear();
    ret = CanIf_Transmit(0xFEu, &dummyPdu);
    Det_GetLastError(&err);
    printf("[Test 4] CanIf_Transmit(0xFE): ret=%u, DET isSet=%u, errorCode=0x%02X\n",
           (unsigned int)ret, (unsigned int)err.isSet, (unsigned int)err.errorCode);

    /* --- Test 5: CanIf_Transmit with NULL pointer --- */
    Det_Clear();
    ret = CanIf_Transmit(0u, NULL);
    Det_GetLastError(&err);
    printf("[Test 5] CanIf_Transmit(NULL): ret=%u, DET isSet=%u, errorCode=0x%02X\n",
           (unsigned int)ret, (unsigned int)err.isSet, (unsigned int)err.errorCode);

    printf("\n[Scenario 5 COMPLETE] All invalid calls should show ret=1, DET isSet=1.\n");
}

/* -------------------------------------------------------------------------
 * main()
 * ------------------------------------------------------------------------- */

int main(int argc, char *argv[])
{
    int scenario = 0; /* 0 = run all */

    if (argc >= 2)
    {
        scenario = atoi(argv[1]);
    }

    printf("============================================================\n");
    printf("  ComPduRCanIf_CommunicationStackDemo\n");
    printf("  Simplified AUTOSAR Communication Stack Demo\n");
    printf("============================================================\n");

    switch (scenario)
    {
        case 1:  Scenario1_PeriodicTx();  break;
        case 2:  Scenario2_EventTx();     break;
        case 3:  Scenario3_RxPath();      break;
        case 4:  Scenario4_RxTimeout();   break;
        case 5:  Scenario5_InvalidId();   break;
        default:
            Scenario1_PeriodicTx();
            Scenario2_EventTx();
            Scenario3_RxPath();
            Scenario4_RxTimeout();
            Scenario5_InvalidId();
            break;
    }

    printf("\n============================================================\n");
    printf("  Demo complete.\n");
    printf("============================================================\n");

    return 0;
}
