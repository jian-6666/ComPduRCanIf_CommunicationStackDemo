# 08 Test Specification
# ComPduRCanIf_CommunicationStackDemo — 测试规格说明

## 1. Test Objectives / 测试目标

The test suite verifies that the communication stack implementation correctly implements all functional requirements. Specifically:

1. **TX path correctness** — signal values are correctly packed, routed, and confirmed
2. **RX path correctness** — received PDU bytes are correctly routed and unpacked into signals
3. **Periodic TX timing** — TxPdu_01 fires at exactly the configured period boundaries
4. **Event TX behavior** — TxPdu_02 fires exactly once when the pending flag is set
5. **RX timeout detection** — timeout fires at the correct tick and exactly once per event
6. **Error handling** — invalid inputs trigger DET errors with correct error codes

> **中文注释：** 测试目标覆盖发送路径、接收路径、周期发送时序、事件发送、超时检测和错误处理六个方面。

---

## 2. Test Scope / 测试范围

### In Scope / 测试范围内

| Area | Coverage |
|------|----------|
| COM layer | `Com_SendSignal`, `Com_ReceiveSignal`, `Com_MainFunctionTx`, `Com_MainFunctionRx`, `Com_RxIndication`, `Com_TxConfirmation` |
| PduR layer | `PduR_ComTransmit`, `PduR_CanIfRxIndication`, `PduR_CanIfTxConfirmation` |
| CanIf layer | `CanIf_Transmit`, `CanIf_RxIndication`, `CanIf_MainFunction` |
| DET module | `Det_ReportError`, `Det_GetLastError`, `Det_HasError`, `Det_Clear` |
| Integration | Full TX path (App → COM → PduR → CanIf → confirmation) |
| Integration | Full RX path (CanIf injection → PduR → COM → App) |

### Out of Scope / 测试范围外

- `Demo_Log` output formatting (visual inspection only)
- `App_MainFunction` signal computation logic
- Build system correctness (Makefile/CMakeLists.txt)

---

## 3. Test Environment / 测试环境

| Item | Specification |
|------|---------------|
| Language | C11 |
| Compiler | GCC 7+ with `-Wall -Wextra` |
| Test framework | Custom assert-based (no external dependencies) |
| Test runner | `test/test_main.c` |
| Build command | `make test` |
| Platform | Linux, Windows (MinGW), macOS |
| External deps | None |

### Test Isolation / 测试隔离

Each test case calls the following before executing:
```c
Det_Init();
Det_Clear();
CanIf_Init(&CanIf_TestCfg);
PduR_Init(&PduR_Config);
Com_Init(&Com_Config);
Demo_SetTick(0u);
```

This ensures no state leaks between test cases.

> **中文注释：** 每个测试用例独立初始化所有模块，确保测试间无状态污染。

---

## 4. Test Item List / 测试用例列表

### 4.1 TX Path Tests (`test_tx_path.c`)

| ID | Test Name | Input | Expected Output | Pass Criteria |
|----|-----------|-------|-----------------|---------------|
| TX-01 | SendSignal valid TX signal | `Com_SendSignal(VEHICLE_SPEED, &120)` | Returns `E_OK` | Return value == `E_OK` |
| TX-02 | SendSignal event signal sets pending | `Com_SendSignal(EVENT_SIGNAL, &0xA5)` then `Com_MainFunctionTx()` | No DET error | `Det_HasError() == FALSE` |
| TX-03 | Periodic TX fires at tick 100 | 100 ticks of `Com_MainFunctionTx` + `CanIf_MainFunction` | TX path executes without error | `Det_HasError() == FALSE` after 100 ticks |
| TX-04 | Full TX path no DET errors | Write known values, advance 100 ticks | No DET errors throughout | `Det_HasError() == FALSE` |
| TX-05 | TxConfirmation clears pending state | Write event signal, run full cycle | No DET error after confirmation | `Det_HasError() == FALSE` |

### 4.2 RX Path Tests (`test_rx_path.c`)

| ID | Test Name | Input | Expected Output | Pass Criteria |
|----|-----------|-------|-----------------|---------------|
| RX-01 | RxIndication propagates DoorState | Inject `{0x01, 0x1E, ...}` via `CanIf_RxIndication` | `DoorState == 1`, `Temperature == 30` | Both signal values match injected bytes |
| RX-02 | Valid RX path no DET errors | Inject valid PDU | No DET error | `Det_HasError() == FALSE` |
| RX-03 | Second injection overwrites values | Inject `{0x01, 0x0A}` then `{0x00, 0x32}` | `DoorState == 0`, `Temperature == 50` | Second injection values are returned |
| RX-04 | ReceiveSignal returns E_OK | Inject PDU, call `Com_ReceiveSignal` | Returns `E_OK`, correct value | Return value == `E_OK` and value matches |

### 4.3 Timeout Tests (`test_timeout.c`)

| ID | Test Name | Input | Expected Output | Pass Criteria |
|----|-----------|-------|-----------------|---------------|
| TO-01 | No timeout at exactly 300 ticks | 300 calls to `Com_MainFunctionRx` | No DET error | `Det_HasError() == FALSE` |
| TO-02 | Timeout fires at tick 301 | 301 calls to `Com_MainFunctionRx` | DET error with `DET_E_TIMEOUT` | `Det_HasError() == TRUE` and `errorCode == DET_E_TIMEOUT` |
| TO-03 | Timeout fires exactly once | 350 calls to `Com_MainFunctionRx` | Exactly 1 timeout event | `timeoutCount == 1` |
| TO-04 | RxIndication resets counter | 200 ticks, inject RX, 300 more ticks | No timeout in second 300 ticks | `Det_HasError() == FALSE` after reset |

### 4.4 Periodic TX Tests (`test_periodic_tx.c`)

| ID | Test Name | Input | Expected Output | Pass Criteria |
|----|-----------|-------|-----------------|---------------|
| PT-01 | TX fires exactly twice in 250 ticks | 250 ticks of `Com_MainFunctionTx` | TX at ticks 100 and 200 | `txCount == 2` |
| PT-02 | No TX before tick 100 | 99 ticks of `Com_MainFunctionTx` | No DET error | `Det_HasError() == FALSE` |
| PT-03 | TX fires at tick 100 without error | 100 ticks of `Com_MainFunctionTx` | No DET error at tick 100 | `Det_HasError() == FALSE` |
| PT-04 | Three transmissions in 300 ticks | 300 ticks of `Com_MainFunctionTx` | TX at ticks 100, 200, 300 | `txCount == 3` |

### 4.5 Invalid ID / Error Handling Tests (`test_invalid_id.c`)

| ID | Test Name | Input | Expected Output | Pass Criteria |
|----|-----------|-------|-----------------|---------------|
| ERR-01 | COM SendSignal invalid signal ID | `Com_SendSignal(0xFF, data)` | `E_NOT_OK`, DET error set | `ret == E_NOT_OK` and `err.isSet == TRUE` |
| ERR-02 | COM SendSignal NULL pointer | `Com_SendSignal(VEHICLE_SPEED, NULL)` | `E_NOT_OK`, `DET_E_PARAM_POINTER` | `ret == E_NOT_OK` and `errorCode == 0x01` |
| ERR-03 | COM ReceiveSignal NULL pointer | `Com_ReceiveSignal(DOOR_STATE, NULL)` | `E_NOT_OK`, DET error set | `ret == E_NOT_OK` and `err.isSet == TRUE` |
| ERR-04 | COM ReceiveSignal invalid ID | `Com_ReceiveSignal(0xFF, &val)` | `E_NOT_OK`, DET error set | `ret == E_NOT_OK` and `err.isSet == TRUE` |
| ERR-05 | PduR ComTransmit unmapped ID | `PduR_ComTransmit(0xFE, &pdu)` | `E_NOT_OK`, DET error set | `ret == E_NOT_OK` and `err.isSet == TRUE` |
| ERR-06 | PduR ComTransmit NULL pointer | `PduR_ComTransmit(0, NULL)` | `E_NOT_OK`, DET error set | `ret == E_NOT_OK` and `err.isSet == TRUE` |
| ERR-07 | CanIf Transmit invalid PDU ID | `CanIf_Transmit(0xFE, &pdu)` | `E_NOT_OK`, `DET_E_INVALID_PDU_ID` | `ret == E_NOT_OK` and `errorCode == 0x02` |
| ERR-08 | CanIf Transmit NULL pointer | `CanIf_Transmit(0, NULL)` | `E_NOT_OK`, `DET_E_PARAM_POINTER` | `ret == E_NOT_OK` and `errorCode == 0x01` |
| ERR-09 | CanIf RxIndication invalid PDU ID | `CanIf_RxIndication(0xFE, &pdu)` | DET error set | `err.isSet == TRUE` |

---

## 5. Test Coverage Summary / 测试覆盖率汇总

| Requirement | Test IDs | Status |
|-------------|----------|--------|
| FR-TX-01: Signal packing | TX-01, TX-04 | Covered |
| FR-TX-02: Periodic TX | PT-01, PT-02, PT-03, PT-04 | Covered |
| FR-TX-03: Event TX | TX-02, TX-05 | Covered |
| FR-TX-04: PduR TX routing | TX-03, TX-04 | Covered |
| FR-TX-05: CanIf TX buffering | TX-03, TX-04 | Covered |
| FR-TX-06: TX confirmation | TX-05 | Covered |
| FR-TX-07: TX pending flag clear | TX-05 | Covered |
| FR-RX-01: CanIf RX indication | RX-01, RX-02 | Covered |
| FR-RX-02: PduR RX routing | RX-01, RX-02 | Covered |
| FR-RX-03: COM RX buffer update | RX-01, RX-03 | Covered |
| FR-RX-04: Signal extraction | RX-01, RX-04 | Covered |
| FR-TO-01: Timeout detection | TO-01, TO-02, TO-03 | Covered |
| FR-TO-02: Timeout counter reset | TO-04 | Covered |
| FR-ERR-01: Invalid PDU ID | ERR-01, ERR-04, ERR-05, ERR-07, ERR-09 | Covered |
| FR-ERR-02: NULL pointer | ERR-02, ERR-03, ERR-06, ERR-08 | Covered |

---

## 6. Pass Criteria Summary / 通过标准汇总

The test suite passes when:

1. **All 25+ test cases show `[PASS]`** in the test output
2. **Zero `[FAIL]` lines** appear in the output
3. **Final summary line** shows `0 failed`
4. **No crash or segfault** occurs during test execution
5. **Compilation** succeeds with zero warnings under `-Wall -Wextra`

### Expected Final Output / 预期最终输出

```
=== ComPduRCanIf Test Suite ===

--- TX Path Tests ---
  [PASS] Com_SendSignal(VEHICLE_SPEED) returns E_OK
  [PASS] Com_SendSignal(EVENT_SIGNAL) returns E_OK
  [PASS] Event TX: no DET error after MainFunctionTx
  [PASS] Periodic TX: TxPdu_01 fires at tick 100 without error
  [PASS] Full TX path: no DET errors
  [PASS] TxConfirmation: no DET error after full cycle

--- RX Path Tests ---
  [PASS] RX path: DoorState == 1 after injection
  [PASS] RX path: Temperature == 30 after injection
  [PASS] RX path: no DET error on valid injection
  [PASS] RX path: DoorState overwritten to 0
  [PASS] RX path: Temperature overwritten to 50
  [PASS] Com_ReceiveSignal returns E_OK for valid signal
  [PASS] Com_ReceiveSignal returns correct DoorState value

--- Timeout Tests ---
  [PASS] Timeout: no DET error at exactly 300 ticks
  [PASS] Timeout: DET error fires at tick 301
  [PASS] Timeout: error code is DET_E_TIMEOUT
  [PASS] Timeout: fires exactly once over 350 ticks
  [PASS] Timeout: counter reset by RxIndication, no timeout in next 300 ticks

--- Periodic TX Tests ---
  [PASS] Periodic TX: fires exactly 2 times in 250 ticks
  [PASS] Periodic TX: no DET error before tick 100
  [PASS] Periodic TX: tick 100 TX fires without DET error
  [PASS] Periodic TX: fires exactly 3 times in 300 ticks

--- Invalid ID Tests ---
  [PASS] COM: SendSignal invalid ID returns E_NOT_OK
  [PASS] COM: SendSignal invalid ID sets DET error
  [PASS] COM: SendSignal NULL ptr returns E_NOT_OK
  [PASS] COM: SendSignal NULL ptr sets DET error
  [PASS] COM: SendSignal NULL ptr error code correct
  ... (all 9 error test cases)

=== TOTAL: 30 passed, 0 failed ===
```

> **中文注释：** 所有测试用例显示 `[PASS]`，最终行显示 `0 failed` 即为通过。

---

## 7. Test Execution Instructions / 测试执行说明

```bash
# Build and run all tests
cd ComPduRCanIf_CommunicationStackDemo
make test

# Build test executable only (without running)
make ComPduRCanIf_Tests

# Run test executable directly
./ComPduRCanIf_Tests

# Run with CMake
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure -V
```

---

## 8. Defect Reporting / 缺陷报告

If a test fails, record the following information:

| Field | Description |
|-------|-------------|
| Test ID | e.g., `TO-02` |
| Test Name | e.g., `Timeout fires at tick 301` |
| Actual Output | The `[FAIL]` message from the test output |
| Expected Output | As defined in the test item list above |
| Environment | OS, GCC version, build command used |
| Reproduction | Steps to reproduce the failure |

> **中文注释：** 记录失败的测试 ID、实际输出、预期输出和环境信息，便于定位和修复问题。
