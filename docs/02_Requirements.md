# 02 Requirements
# ComPduRCanIf_CommunicationStackDemo — 需求规格

## 1. Functional Requirements — TX Path / 功能需求：发送路径

### FR-TX-01: Signal Packing
The COM layer shall pack signal values into the correct byte positions of the owning TX PDU buffer when `Com_SendSignal` is called.

- VehicleSpeed (uint16) → TxPdu_01 bytes 0–1, little-endian
- EngineSpeed (uint16) → TxPdu_01 bytes 2–3, little-endian
- EventSignal (uint8) → TxPdu_02 byte 0

> **中文注释：** COM 层负责将信号值按字节偏移量打包到 PDU 缓冲区，uint16 采用小端序。

### FR-TX-02: Periodic Transmission
The COM layer shall transmit TxPdu_01 periodically every 100 ticks via `Com_MainFunctionTx`. The first transmission shall occur at tick 100 (not tick 0).

- Period: 100 ticks (configurable via `COM_TXPDU_01_PERIOD`)
- Trigger: `Com_MainFunctionTx()` called each tick
- Action: calls `PduR_ComTransmit(COM_TXPDU_01_ID, &pduInfo)`

### FR-TX-03: Event-Triggered Transmission
The COM layer shall transmit TxPdu_02 immediately (on the next `Com_MainFunctionTx` call) when `Com_SendSignal` is called for any signal mapped to TxPdu_02.

- Trigger: `Com_SendSignal(COM_SIGNAL_EVENT_SIGNAL, ...)` sets TX_PENDING flag
- Action: `Com_MainFunctionTx` detects pending flag and calls `PduR_ComTransmit`
- The pending flag shall be cleared after transmission

> **中文注释：** 事件触发发送：写入 EventSignal 后，下一个 MainFunctionTx 调用立即发送 TxPdu_02。

### FR-TX-04: PduR TX Routing
The PduR layer shall route TX PDUs from the COM ID space to the CanIf ID space using a static compile-time routing table.

| COM PDU ID | CanIf PDU ID |
|------------|--------------|
| COM_TXPDU_01_ID (0) | CANIF_TXPDU_01_ID (0) |
| COM_TXPDU_02_ID (1) | CANIF_TXPDU_02_ID (1) |

### FR-TX-05: CanIf TX Buffering
The CanIf layer shall store the PDU data in an internal TX buffer when `CanIf_Transmit` is called, and set a pending flag for that PDU.

### FR-TX-06: TX Confirmation
The CanIf layer shall call `PduR_CanIfTxConfirmation` with `E_OK` for each pending TX PDU during `CanIf_MainFunction`. PduR shall forward this to `Com_TxConfirmation`.

### FR-TX-07: TX Pending Flag Clearance
The COM layer shall clear the TX_PENDING flag for a PDU when `Com_TxConfirmation` is called for that PDU, regardless of the result parameter value.

---

## 2. Functional Requirements — RX Path / 功能需求：接收路径

### FR-RX-01: CanIf RX Indication
The CanIf layer shall accept incoming PDU data via `CanIf_RxIndication` and immediately forward it to `PduR_CanIfRxIndication`.

### FR-RX-02: PduR RX Routing
The PduR layer shall route RX PDUs from the CanIf ID space to the COM ID space.

| CanIf PDU ID | COM PDU ID |
|--------------|------------|
| CANIF_RXPDU_01_ID (0) | COM_RXPDU_01_ID (0) |

### FR-RX-03: COM RX Buffer Update
The COM layer shall copy the received PDU bytes into the internal RX PDU buffer when `Com_RxIndication` is called, and reset the timeout counter for that PDU to zero.

> **中文注释：** 收到新数据时，COM 层将数据复制到 RX 缓冲区，并将超时计数器清零。

### FR-RX-04: Signal Extraction
The COM layer shall extract signal values from the RX PDU buffer at the configured byte offsets when `Com_ReceiveSignal` is called.

- DoorState (uint8) ← RxPdu_01 byte 0
- Temperature (uint8) ← RxPdu_01 byte 1

---

## 3. Functional Requirements — Timeout / 功能需求：超时检测

### FR-TO-01: Timeout Detection
The COM layer shall detect an RX timeout for RxPdu_01 when `Com_MainFunctionRx` has been called more than 300 consecutive times without an intervening `Com_RxIndication` for that PDU.

- Threshold: 300 ticks (configurable via `COM_RXPDU_TIMEOUT_THRESHOLD`)
- Action on timeout: log via `Demo_Log` and call `Det_ReportError` with `DET_E_TIMEOUT`
- The timeout shall fire exactly once per timeout event (not on every subsequent tick)

> **中文注释：** 超时阈值为 300 个 tick，超时后记录日志并上报 DET 错误，每次超时事件只触发一次。

### FR-TO-02: Timeout Counter Reset
The COM layer shall reset the RX timeout counter for a PDU to zero when `Com_RxIndication` is called for that PDU.

---

## 4. Functional Requirements — Error Handling / 功能需求：错误处理

### FR-ERR-01: Invalid PDU ID Detection
All public APIs in COM, PduR, and CanIf that accept a PDU ID shall validate the ID against the configured count. If the ID is out of range, the function shall:
1. Call `Det_ReportError` with the module's ID and `DET_E_INVALID_PDU_ID`
2. Return `E_NOT_OK` (for functions with a return value)
3. Not modify any internal state

### FR-ERR-02: NULL Pointer Detection
All public APIs in COM, PduR, and CanIf that accept pointer parameters shall check for NULL. If a NULL pointer is detected, the function shall:
1. Call `Det_ReportError` with the module's ID and `DET_E_PARAM_POINTER`
2. Return `E_NOT_OK` (for functions with a return value)
3. Not dereference the NULL pointer

> **中文注释：** 所有接受指针参数的 API 必须检查 NULL，接受 PDU ID 的 API 必须检查范围，违规时上报 DET 错误。

### FR-ERR-03: DET Single-Slot Buffer
The DET module shall store the most recently reported error in a single-slot buffer. The buffer shall be readable via `Det_GetLastError` and clearable via `Det_Clear`.

### FR-ERR-04: TX Confirmation Failure Handling
If `Com_TxConfirmation` is called with `E_NOT_OK`, the COM layer shall log the failure and clear the TX_PENDING flag. No retry shall be attempted.

---

## 5. Functional Requirements — Scheduling / 功能需求：调度

### FR-SCH-01: Main Loop Order
The main scheduling loop shall call functions in the following order each tick:
1. `App_MainFunction(tick)`
2. `Com_MainFunctionTx()`
3. `Com_MainFunctionRx()`
4. `CanIf_MainFunction()`

### FR-SCH-02: Tick Counter
The tick counter shall start at 1 and increment by 1 each iteration. `Demo_SetTick` and `Det_SetCurrentTick` shall be called at the start of each tick to synchronize log timestamps.

---

## 6. Non-Functional Requirements / 非功能需求

### NFR-01: Portability
The project shall compile and run without modification on:
- Linux (GCC 7+)
- Windows (MinGW-w64 GCC 7+)
- macOS (Apple Clang 10+)

No platform-specific APIs (POSIX, Win32) shall be used in the stack modules. Only C11 standard library headers (`stdint.h`, `stdbool.h`, `stdio.h`, `string.h`) are permitted.

> **中文注释：** 代码必须跨平台，不依赖任何操作系统特定 API。

### NFR-02: No External Dependencies
The project shall have zero external library dependencies. All required types and utilities are self-contained within the project.

### NFR-03: Clean Compilation
The project shall compile with zero warnings under `-Wall -Wextra` with GCC or Clang.

### NFR-04: Determinism
Given the same sequence of inputs (signal writes and RX injections), the stack shall produce identical output on every run. No random or time-dependent behavior is permitted.

### NFR-05: Code Readability
All public APIs shall have Doxygen-style comments. All configuration constants shall have descriptive names with the module prefix (e.g., `COM_TXPDU_01_PERIOD`).

---

## 7. Configuration Requirements / 配置需求

### CR-01: Compile-Time Configuration
All timing parameters, PDU counts, signal counts, and PDU IDs shall be defined as preprocessor constants in the `config/` header files. No magic numbers shall appear in source files.

### CR-02: Static Routing Table
The PduR routing table shall be defined as a `const` array in `Demo_Config.c` and referenced via `PduR_Config`. The table shall not be modifiable at runtime.

### CR-03: Signal Descriptor Table
The COM signal descriptor table shall be defined as a `const` array in `Demo_Config.c`. Each entry specifies the signal's PDU ID, byte offset, byte length, and TX/RX direction.

> **中文注释：** 所有配置均为编译期常量，路由表和信号描述符表在 `Demo_Config.c` 中定义为 `const` 数组。

---

## 8. Test Requirements / 测试需求

### TR-01: TX Path Coverage
Tests shall verify the complete TX path from `Com_SendSignal` through `PduR_ComTransmit`, `CanIf_Transmit`, `CanIf_MainFunction`, and `Com_TxConfirmation`.

### TR-02: RX Path Coverage
Tests shall verify the complete RX path from `CanIf_RxIndication` through `PduR_CanIfRxIndication`, `Com_RxIndication`, and `Com_ReceiveSignal`.

### TR-03: Timeout Coverage
Tests shall verify:
- No timeout fires at exactly 300 ticks
- Timeout fires at tick 301
- Timeout fires exactly once per event
- `Com_RxIndication` resets the timeout counter

### TR-04: Error Handling Coverage
Tests shall verify that every API returns `E_NOT_OK` and sets a DET error for:
- Invalid signal IDs (COM)
- Invalid PDU IDs (COM, PduR, CanIf)
- NULL pointer arguments (COM, PduR, CanIf)

### TR-05: Periodic TX Timing Coverage
Tests shall verify:
- TxPdu_01 fires at tick 100, 200, 300 (not before)
- TxPdu_01 fires exactly N times in N×100 ticks

### TR-06: Test Isolation
Each test case shall call `_Init` for all modules under test and `Det_Clear()` before executing, ensuring no state leaks between test cases.

> **中文注释：** 每个测试用例必须独立初始化所有模块，避免状态污染。

---

## 9. Requirements Traceability Matrix / 需求追溯矩阵

| Requirement ID | Description | Source File | Test Coverage |
|----------------|-------------|-------------|---------------|
| FR-TX-01 | Signal packing | `Com.c` | `test_tx_path.c` TX-01, TX-04 |
| FR-TX-02 | Periodic TX | `Com.c` | `test_periodic_tx.c` PT-01 to PT-04 |
| FR-TX-03 | Event TX | `Com.c` | `test_tx_path.c` TX-02, TX-05 |
| FR-TX-04 | PduR TX routing | `PduR.c` | `test_tx_path.c` TX-03 |
| FR-TX-05 | CanIf TX buffering | `CanIf.c` | `test_tx_path.c` TX-03 |
| FR-TX-06 | TX confirmation | `CanIf.c`, `PduR.c`, `Com.c` | `test_tx_path.c` TX-05 |
| FR-TX-07 | TX pending flag clear | `Com.c` | `test_tx_path.c` TX-05 |
| FR-RX-01 | CanIf RX indication | `CanIf.c` | `test_rx_path.c` RX-01 |
| FR-RX-02 | PduR RX routing | `PduR.c` | `test_rx_path.c` RX-01 |
| FR-RX-03 | COM RX buffer update | `Com.c` | `test_rx_path.c` RX-01, RX-03 |
| FR-RX-04 | Signal extraction | `Com.c` | `test_rx_path.c` RX-04 |
| FR-TO-01 | Timeout detection | `Com.c` | `test_timeout.c` TO-01, TO-02, TO-03 |
| FR-TO-02 | Timeout counter reset | `Com.c` | `test_timeout.c` TO-04 |
| FR-ERR-01 | Invalid PDU ID | `Com.c`, `PduR.c`, `CanIf.c` | `test_invalid_id.c` ERR-01, ERR-04 to ERR-09 |
| FR-ERR-02 | NULL pointer | `Com.c`, `PduR.c`, `CanIf.c` | `test_invalid_id.c` ERR-02, ERR-03, ERR-06, ERR-08 |
| FR-ERR-03 | DET single-slot buffer | `Det.c` | All error tests |
| FR-ERR-04 | TX confirmation failure | `Com.c` | `test_tx_path.c` TX-05 |
| FR-SCH-01 | Main loop order | `main.c` | Scenario tests |
| FR-SCH-02 | Tick counter | `main.c` | All tick-based tests |
| NFR-01 | Portability | All | Build on Linux/Windows/macOS |
| NFR-02 | No external deps | All | `make` with no extra flags |
| NFR-03 | Clean compilation | All | `gcc -Wall -Wextra` zero warnings |
| NFR-04 | Determinism | All | Same input → same output |
| CR-01 | Compile-time config | `config/*.h` | Configuration review |
| CR-02 | Static routing table | `Demo_Config.c` | `test_tx_path.c`, `test_rx_path.c` |
| CR-03 | Signal descriptor table | `Demo_Config.c` | `test_tx_path.c`, `test_rx_path.c` |

> **中文注释：** 需求追溯矩阵将每条需求与实现文件和测试用例关联，便于验证需求覆盖率。
