/**
 * @file test_invalid_id.c
 * @brief DET error tests for invalid IDs and NULL pointers.
 *
 * Verifies that all module APIs return E_NOT_OK and call Det_ReportError
 * when passed invalid PDU IDs or NULL pointers.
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

int Test_InvalidId(void)
{
    int failures = 0;
    Std_ReturnType ret;
    Det_ErrorType  err;
    uint8 dummyData[8] = {0u};
    PduInfoType dummyPdu = { dummyData, 8u };

    /* --- COM: invalid signal ID --- */
    Init_Stack();
    Det_Clear();
    ret = Com_SendSignal(0xFFu, dummyData);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "COM: SendSignal invalid ID returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "COM: SendSignal invalid ID sets DET error");

    /* --- COM: NULL pointer to SendSignal --- */
    Init_Stack();
    Det_Clear();
    ret = Com_SendSignal(COM_SIGNAL_VEHICLE_SPEED, NULL);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "COM: SendSignal NULL ptr returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "COM: SendSignal NULL ptr sets DET error");
    TEST_ASSERT(err.errorCode == DET_E_PARAM_POINTER, "COM: SendSignal NULL ptr error code correct");

    /* --- COM: NULL pointer to ReceiveSignal --- */
    Init_Stack();
    Det_Clear();
    ret = Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE, NULL);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "COM: ReceiveSignal NULL ptr returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "COM: ReceiveSignal NULL ptr sets DET error");

    /* --- COM: invalid signal ID for ReceiveSignal --- */
    Init_Stack();
    Det_Clear();
    {
        uint8 val = 0u;
        ret = Com_ReceiveSignal(0xFFu, &val);
    }
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "COM: ReceiveSignal invalid ID returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "COM: ReceiveSignal invalid ID sets DET error");

    /* --- PduR: unmapped COM PDU ID --- */
    Init_Stack();
    Det_Clear();
    ret = PduR_ComTransmit(0xFEu, &dummyPdu);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "PduR: ComTransmit unmapped ID returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "PduR: ComTransmit unmapped ID sets DET error");

    /* --- PduR: NULL pointer --- */
    Init_Stack();
    Det_Clear();
    ret = PduR_ComTransmit(0u, NULL);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "PduR: ComTransmit NULL ptr returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "PduR: ComTransmit NULL ptr sets DET error");

    /* --- CanIf: invalid TX PDU ID --- */
    Init_Stack();
    Det_Clear();
    ret = CanIf_Transmit(0xFEu, &dummyPdu);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "CanIf: Transmit invalid ID returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "CanIf: Transmit invalid ID sets DET error");
    TEST_ASSERT(err.errorCode == DET_E_INVALID_PDU_ID, "CanIf: Transmit invalid ID error code correct");

    /* --- CanIf: NULL pointer to Transmit --- */
    Init_Stack();
    Det_Clear();
    ret = CanIf_Transmit(0u, NULL);
    Det_GetLastError(&err);
    TEST_ASSERT(ret == E_NOT_OK,       "CanIf: Transmit NULL ptr returns E_NOT_OK");
    TEST_ASSERT(err.isSet == TRUE,     "CanIf: Transmit NULL ptr sets DET error");
    TEST_ASSERT(err.errorCode == DET_E_PARAM_POINTER, "CanIf: Transmit NULL ptr error code correct");

    /* --- CanIf: invalid RX PDU ID --- */
    Init_Stack();
    Det_Clear();
    CanIf_RxIndication(0xFEu, &dummyPdu);
    Det_GetLastError(&err);
    TEST_ASSERT(err.isSet == TRUE,     "CanIf: RxIndication invalid ID sets DET error");

    return failures;
}
