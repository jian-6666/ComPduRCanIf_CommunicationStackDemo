# 05 Interface Specification
# ComPduRCanIf_CommunicationStackDemo — 接口规格说明

## Conventions / 约定

- All functions return `Std_ReturnType` (`uint8`) unless noted as `void`.
- `E_OK` = 0, `E_NOT_OK` = 1.
- `PduIdType` = `uint16`.
- All modules must be initialized before any other API is called.
- DET errors are reported via `Det_ReportError` and do not throw exceptions.

> **中文注释：** 所有返回 `Std_ReturnType` 的函数：0 表示成功，1 表示失败。模块必须先初始化再调用其他 API。

---

## 1. Application Layer (App) / 应用层接口

**Header:** `inc/App.h`

---

### `App_Init`

```c
void App_Init(void);
```

**Description:** Initializes the Application layer. Resets internal signal values and change-detection sentinels.

**Parameters:** None

**Return:** `void`

**Calling constraints:** Must be called once before `App_MainFunction`. Safe to call multiple times (re-initializes state).

**Side effects:** Resets `App_VehicleSpeed`, `App_EngineSpeed`, `App_LastDoorState`, `App_LastTemperature` to initial values.

> **中文注释：** 初始化应用层内部状态，可多次调用（重新初始化）。

---

### `App_MainFunction`

```c
void App_MainFunction(uint32 currentTick);
```

**Description:** Application periodic main function. Called once per tick. Computes new signal values, writes them to COM, reads RX signals from COM, and logs changes.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `currentTick` | `uint32` | Current simulation tick (1-based) |

**Return:** `void`

**Calling constraints:** Must be called after `App_Init`. Must be called before `Com_MainFunctionTx` in the scheduling loop.

**Behavior per tick:**
- Computes `VehicleSpeed = (tick % 256) + 60` (range: 60–315)
- Computes `EngineSpeed = (tick % 512) + 800` (range: 800–1311)
- Calls `Com_SendSignal` for both TX signals
- At `tick == 50`: writes `EventSignal = 0xA5` to trigger event TX
- Reads `DoorState` and `Temperature` via `Com_ReceiveSignal`
- Logs signal values only when they change

---

## 2. COM Layer (Com) / COM 层接口

**Header:** `inc/Com.h`  
**Config:** `config/Com_Cfg.h`

---

### `Com_Init`

```c
void Com_Init(const Com_ConfigType *configPtr);
```

**Description:** Initializes the COM module. Zeros all signal buffers, PDU buffers, TX counters, pending flags, and timeout counters.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `configPtr` | `const Com_ConfigType *` | Pointer to static COM configuration |

**Return:** `void`

**Error conditions:** If `configPtr` is NULL, behavior is undefined (no DET check at init level).

**Calling constraints:** Must be called before any other COM API. Typically called once at startup.

> **中文注释：** 初始化 COM 模块，清零所有缓冲区和状态标志。

---

### `Com_SendSignal`

```c
Std_ReturnType Com_SendSignal(uint8 signalId, const void *signalDataPtr);
```

**Description:** Writes a signal value into the COM TX PDU buffer at the signal's configured byte offset. For event-triggered PDUs, sets the TX_PENDING flag.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `signalId` | `uint8` | Signal identifier (0 to `COM_NUM_SIGNALS - 1`) |
| `signalDataPtr` | `const void *` | Pointer to the signal value (uint8 or uint16) |

**Return:**
| Value | Condition |
|-------|-----------|
| `E_OK` | Signal packed successfully |
| `E_NOT_OK` | `signalId >= COM_NUM_SIGNALS` or `signalDataPtr == NULL` |

**Error conditions:**
- `signalId >= COM_NUM_SIGNALS` → `Det_ReportError(COM_MODULE_ID, 0, apiId, DET_E_INVALID_PDU_ID)`
- `signalDataPtr == NULL` → `Det_ReportError(COM_MODULE_ID, 0, apiId, DET_E_PARAM_POINTER)`

**Calling constraints:** COM must be initialized. `signalId` must be a TX signal (isTx == TRUE); calling with an RX signal ID is valid but has no effect on TX buffers.

> **中文注释：** 将信号值打包到 TX PDU 缓冲区，事件触发 PDU 同时设置 pending 标志。

---

### `Com_ReceiveSignal`

```c
Std_ReturnType Com_ReceiveSignal(uint8 signalId, void *signalDataPtr);
```

**Description:** Reads the latest received signal value from the COM RX PDU buffer.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `signalId` | `uint8` | Signal identifier (0 to `COM_NUM_SIGNALS - 1`) |
| `signalDataPtr` | `void *` | Pointer to buffer that receives the signal value |

**Return:**
| Value | Condition |
|-------|-----------|
| `E_OK` | Signal read successfully |
| `E_NOT_OK` | `signalId >= COM_NUM_SIGNALS` or `signalDataPtr == NULL` |

**Error conditions:**
- `signalId >= COM_NUM_SIGNALS` → `Det_ReportError` with `DET_E_INVALID_PDU_ID`
- `signalDataPtr == NULL` → `Det_ReportError` with `DET_E_PARAM_POINTER`

**Note:** Returns the last received value. If no RX indication has been received, returns the initial value (0).

---

### `Com_MainFunctionTx`

```c
void Com_MainFunctionTx(void);
```

**Description:** COM TX periodic main function. Must be called once per tick. Manages TX counters for periodic PDUs and TX_PENDING flags for event-triggered PDUs. Calls `PduR_ComTransmit` when a PDU is due.

**Parameters:** None

**Return:** `void`

**Calling constraints:** Must be called after `App_MainFunction` and before `CanIf_MainFunction` in the scheduling loop.

**Behavior:**
- For each periodic TX PDU: increments counter; if counter >= period, resets counter and calls `PduR_ComTransmit`
- For each event-triggered TX PDU: if TX_PENDING flag is set, clears flag and calls `PduR_ComTransmit`

> **中文注释：** 每个 tick 调用一次，处理周期发送计数器和事件发送 pending 标志。

---

### `Com_MainFunctionRx`

```c
void Com_MainFunctionRx(void);
```

**Description:** COM RX periodic main function. Must be called once per tick. Increments RX timeout counters. Fires a timeout event (DET error + log) when a counter exceeds the configured threshold.

**Parameters:** None

**Return:** `void`

**Calling constraints:** Must be called after `Com_MainFunctionTx` in the scheduling loop.

---

### `Com_RxIndication`

```c
void Com_RxIndication(PduIdType rxPduId, const PduInfoType *pduInfoPtr);
```

**Description:** Called by PduR to deliver a received PDU to COM. Copies the PDU bytes into the RX buffer and resets the timeout counter.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `rxPduId` | `PduIdType` | COM-layer RX PDU identifier |
| `pduInfoPtr` | `const PduInfoType *` | Received PDU data and length |

**Return:** `void`

**Error conditions:**
- `rxPduId >= COM_NUM_RX_PDUS` → `Det_ReportError` with `DET_E_INVALID_PDU_ID`
- `pduInfoPtr == NULL` → `Det_ReportError` with `DET_E_PARAM_POINTER`

> **中文注释：** 由 PduR 调用，将接收到的 PDU 数据复制到 RX 缓冲区并重置超时计数器。

---

### `Com_TxConfirmation`

```c
void Com_TxConfirmation(PduIdType txPduId, Std_ReturnType result);
```

**Description:** Called by PduR to confirm that a TX PDU was successfully transmitted. Clears the TX_PENDING flag and sets the TX_CONFIRM flag.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `txPduId` | `PduIdType` | COM-layer TX PDU identifier |
| `result` | `Std_ReturnType` | `E_OK` if successful, `E_NOT_OK` if failed |

**Return:** `void`

**Error conditions:**
- `txPduId >= COM_NUM_TX_PDUS` → `Det_ReportError` with `DET_E_INVALID_PDU_ID`

**Note:** TX_PENDING flag is cleared regardless of `result` to prevent stuck state.

---

## 3. PduR Layer (PduR) / PduR 层接口

**Header:** `inc/PduR.h`  
**Config:** `config/PduR_Cfg.h`

---

### `PduR_Init`

```c
void PduR_Init(const PduR_ConfigType *configPtr);
```

**Description:** Initializes the PduR module with the static routing configuration.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `configPtr` | `const PduR_ConfigType *` | Pointer to PduR routing table configuration |

**Return:** `void`

---

### `PduR_ComTransmit`

```c
Std_ReturnType PduR_ComTransmit(PduIdType comPduId, const PduInfoType *pduInfoPtr);
```

**Description:** Routes a TX PDU from COM to CanIf. Looks up the TX routing table for the given COM PDU ID and calls `CanIf_Transmit` with the mapped CanIf PDU ID.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `comPduId` | `PduIdType` | COM-layer TX PDU identifier |
| `pduInfoPtr` | `const PduInfoType *` | PDU data and length |

**Return:**
| Value | Condition |
|-------|-----------|
| `E_OK` | Routing succeeded and CanIf accepted the PDU |
| `E_NOT_OK` | No routing entry found, or `pduInfoPtr == NULL`, or CanIf rejected |

**Error conditions:**
- `pduInfoPtr == NULL` → `Det_ReportError` with `DET_E_PARAM_POINTER`
- No routing entry for `comPduId` → `Det_ReportError` with `DET_E_INVALID_PDU_ID`

> **中文注释：** 查找 TX 路由表，将 COM PDU ID 映射到 CanIf PDU ID，然后调用 CanIf_Transmit。

---

### `PduR_CanIfRxIndication`

```c
void PduR_CanIfRxIndication(PduIdType canIfPduId, const PduInfoType *pduInfoPtr);
```

**Description:** Routes an RX indication from CanIf to COM. Looks up the RX routing table and calls `Com_RxIndication` with the mapped COM PDU ID.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `canIfPduId` | `PduIdType` | CanIf-layer RX PDU identifier |
| `pduInfoPtr` | `const PduInfoType *` | Received PDU data and length |

**Return:** `void`

**Error conditions:**
- `pduInfoPtr == NULL` → `Det_ReportError` with `DET_E_PARAM_POINTER`
- No routing entry for `canIfPduId` → `Det_ReportError` with `DET_E_INVALID_PDU_ID`

---

### `PduR_CanIfTxConfirmation`

```c
void PduR_CanIfTxConfirmation(PduIdType canIfPduId, Std_ReturnType result);
```

**Description:** Routes a TX confirmation from CanIf to COM. Looks up the TX routing table and calls `Com_TxConfirmation` with the mapped COM PDU ID.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `canIfPduId` | `PduIdType` | CanIf-layer TX PDU identifier that was confirmed |
| `result` | `Std_ReturnType` | `E_OK` if successful, `E_NOT_OK` if failed |

**Return:** `void`

---

## 4. CanIf Layer (CanIf) / CanIf 层接口

**Header:** `inc/CanIf.h`  
**Config:** `config/CanIf_Cfg.h`

---

### `CanIf_Init`

```c
void CanIf_Init(const CanIf_ConfigType *configPtr);
```

**Description:** Initializes the CanIf module. Clears all TX buffers and pending flags.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `configPtr` | `const CanIf_ConfigType *` | Pointer to CanIf configuration |

**Return:** `void`

---

### `CanIf_Transmit`

```c
Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *pduInfoPtr);
```

**Description:** Requests transmission of a PDU. Copies the PDU data into the internal TX buffer and sets the pending flag.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `txPduId` | `PduIdType` | TX PDU identifier (0 to `CANIF_NUM_TX_PDUS - 1`) |
| `pduInfoPtr` | `const PduInfoType *` | PDU data and length |

**Return:**
| Value | Condition |
|-------|-----------|
| `E_OK` | PDU stored in TX buffer |
| `E_NOT_OK` | `txPduId >= CANIF_NUM_TX_PDUS` or `pduInfoPtr == NULL` |

**Error conditions:**
- `txPduId >= CANIF_NUM_TX_PDUS` → `Det_ReportError(CANIF_MODULE_ID, 0, apiId, DET_E_INVALID_PDU_ID)`
- `pduInfoPtr == NULL` → `Det_ReportError(CANIF_MODULE_ID, 0, apiId, DET_E_PARAM_POINTER)`

> **中文注释：** 将 PDU 数据存入 TX 缓冲区，设置 pending 标志，等待 MainFunction 处理。

---

### `CanIf_RxIndication`

```c
void CanIf_RxIndication(PduIdType rxPduId, const PduInfoType *pduInfoPtr);
```

**Description:** Indicates reception of a PDU from the CAN bus. Validates the PDU ID and immediately forwards to `PduR_CanIfRxIndication`.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `rxPduId` | `PduIdType` | RX PDU identifier (0 to `CANIF_NUM_RX_PDUS - 1`) |
| `pduInfoPtr` | `const PduInfoType *` | Received PDU data and length |

**Return:** `void`

**Error conditions:**
- `rxPduId >= CANIF_NUM_RX_PDUS` → `Det_ReportError` with `DET_E_INVALID_PDU_ID`
- `pduInfoPtr == NULL` → `Det_ReportError` with `DET_E_PARAM_POINTER`

---

### `CanIf_MainFunction`

```c
void CanIf_MainFunction(void);
```

**Description:** CanIf periodic main function. Processes all pending TX confirmations. For each PDU with a pending flag set, clears the flag and calls `PduR_CanIfTxConfirmation` with `E_OK`.

**Parameters:** None

**Return:** `void`

**Calling constraints:** Must be called last in the scheduling loop (after `Com_MainFunctionRx`).

---

## 5. DET Module (Det) / DET 模块接口

**Header:** `inc/Det.h`

---

### `Det_Init`

```c
void Det_Init(void);
```

**Description:** Initializes the DET module. Clears the error buffer and sets `isSet = FALSE`.

---

### `Det_ReportError`

```c
void Det_ReportError(uint16 moduleId, uint8 instanceId, uint8 apiId, uint8 errorCode);
```

**Description:** Records an error in the single-slot buffer and logs it via `Demo_Log`.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `moduleId` | `uint16` | Module reporting the error (e.g., `COM_MODULE_ID = 0x00B0`) |
| `instanceId` | `uint8` | Instance ID within the module |
| `apiId` | `uint8` | API ID of the function reporting the error |
| `errorCode` | `uint8` | Error code (`DET_E_PARAM_POINTER`, `DET_E_INVALID_PDU_ID`, etc.) |

**Return:** `void`

**Note:** Overwrites any previously stored error (single-slot buffer).

> **中文注释：** 单槽错误缓冲区，新错误会覆盖旧错误，测试时需在每个测试用例前调用 `Det_Clear()`。

---

### `Det_GetLastError`

```c
void Det_GetLastError(Det_ErrorType *errorPtr);
```

**Description:** Copies the last stored error to the caller's buffer.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `errorPtr` | `Det_ErrorType *` | Output buffer; silently ignored if NULL |

---

### `Det_Clear`

```c
void Det_Clear(void);
```

**Description:** Clears the stored error. Sets `isSet = FALSE` and zeros all fields.

---

### `Det_HasError`

```c
boolean Det_HasError(void);
```

**Return:** `TRUE` if an error is currently stored, `FALSE` otherwise.

---

### `Det_SetCurrentTick`

```c
void Det_SetCurrentTick(uint32 tick);
```

**Description:** Updates the tick value used in DET log output. Call at the start of each tick.

---

## 6. Demo_Log Module / 日志模块接口

**Header:** `inc/Demo_Log.h`

---

### `Demo_SetTick`

```c
void Demo_SetTick(uint32 tick);
```

**Description:** Updates the current tick used in log output. Must be called at the start of each tick iteration.

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `tick` | `uint32` | Current tick value (0-based or 1-based) |

---

### `Demo_Log`

```c
void Demo_Log(const char *module, const char *fmt, ...);
```

**Description:** Prints a timestamped log message to stdout.

**Output format:** `[TICK XXXX][MODULE] message\n`

**Parameters:**
| Name | Type | Description |
|------|------|-------------|
| `module` | `const char *` | Module name string (e.g., `"COM"`, `"PDUR"`, `"CANIF"`) |
| `fmt` | `const char *` | printf-style format string |
| `...` | variadic | Arguments for the format string |

**Example output:**
```
[TICK 0100][COM] TxPdu_01 periodic TX triggered
[TICK 0100][PDUR] Routing COM_TXPDU_01 -> CANIF_TXPDU_01
[TICK 0100][CANIF] Transmit PDU 0, length=4
[TICK 0100][CANIF] TxConfirmation PDU 0: E_OK
[TICK 0100][COM] TxConfirmation for TxPdu_01: E_OK
```

> **中文注释：** 日志格式为 `[TICK XXXX][模块名] 消息`，tick 值零填充到 4 位，每次调用后刷新 stdout。

---

## 7. Error Code Reference / 错误码参考

| Constant | Value | Meaning |
|----------|-------|---------|
| `DET_E_PARAM_POINTER` | `0x01` | A required pointer parameter was NULL |
| `DET_E_INVALID_PDU_ID` | `0x02` | PDU ID is out of the valid range |
| `DET_E_UNINIT` | `0x03` | API called before module initialization |
| `DET_E_BUFFER_FULL` | `0x04` | TX buffer has no free slots |
| `DET_E_TIMEOUT` | `0x05` | RX PDU timeout threshold exceeded |

## 8. Module ID Reference / 模块 ID 参考

| Constant | Value | Module |
|----------|-------|--------|
| `COM_MODULE_ID` | `0x00B0` | COM layer |
| `PDUR_MODULE_ID` | `0x0119` | PduR layer |
| `CANIF_MODULE_ID` | `0x0060` | CanIf layer |
| `APP_MODULE_ID` | `0x0200` | Application layer |
| `DET_MODULE_ID` | `0x0015` | DET module |
