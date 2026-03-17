# 04 Data Flow Design
# ComPduRCanIf_CommunicationStackDemo — 数据流设计

## 1. Signal-to-PDU Mapping Table / 信号到 PDU 映射表

This table defines the complete signal configuration. Each signal has a unique ID, belongs to exactly one PDU, and occupies a specific byte range within that PDU's payload.

> **中文注释：** 每个信号有唯一 ID，归属一个 PDU，并在 PDU 载荷中占据固定字节位置。

| Signal Name | Signal ID | Type | PDU Name | PDU ID | Byte Offset | Byte Length | Direction | Trigger |
|-------------|-----------|------|----------|--------|-------------|-------------|-----------|---------|
| VehicleSpeed | 0 | uint16 | TxPdu_01 | COM_TXPDU_01_ID (0) | 0 | 2 | TX | Periodic |
| EngineSpeed | 1 | uint16 | TxPdu_01 | COM_TXPDU_01_ID (0) | 2 | 2 | TX | Periodic |
| EventSignal | 2 | uint8 | TxPdu_02 | COM_TXPDU_02_ID (1) | 0 | 1 | TX | Event |
| DoorState | 3 | uint8 | RxPdu_01 | COM_RXPDU_01_ID (0) | 0 | 1 | RX | On reception |
| Temperature | 4 | uint8 | RxPdu_01 | COM_RXPDU_01_ID (0) | 1 | 1 | RX | On reception |

### PDU Payload Layout / PDU 载荷布局

**TxPdu_01** (8 bytes, periodic, period = 100 ticks):
```
Byte:  [0]      [1]      [2]      [3]      [4]  [5]  [6]  [7]
       VehicleSpeed      EngineSpeed       (unused / padding)
       LSB      MSB      LSB      MSB
```

**TxPdu_02** (8 bytes, event-triggered):
```
Byte:  [0]          [1]  [2]  [3]  [4]  [5]  [6]  [7]
       EventSignal  (unused / padding)
```

**RxPdu_01** (8 bytes, timeout = 300 ticks):
```
Byte:  [0]        [1]          [2]  [3]  [4]  [5]  [6]  [7]
       DoorState  Temperature  (unused / padding)
```

> **中文注释：** uint16 信号采用小端序（低字节在前），uint8 信号直接占一个字节，未使用字节保持为 0。

---

## 2. TX Path — Step-by-Step / 发送路径详解

### Step 1: Application writes signal value

```c
// App.c — App_MainFunction()
uint16 speed = (uint16)((tick % 256) + 60);  // e.g., 160 at tick 100
Com_SendSignal(COM_SIGNAL_VEHICLE_SPEED, &speed);
```

### Step 2: COM packs signal bytes into PDU buffer

```c
// Com.c — Com_SendSignal()
// Signal config: pduId=0, byteOffset=0, byteLength=2, isTx=TRUE
uint16 val = *(uint16*)signalDataPtr;  // val = 160 = 0x00A0
Com_TxPduBuffer[0][0] = (uint8)(val & 0xFF);        // byte 0 = 0xA0
Com_TxPduBuffer[0][1] = (uint8)((val >> 8) & 0xFF); // byte 1 = 0x00
// For event-triggered PDUs: set TxPendingFlag
// For periodic PDUs: no flag needed (timer drives TX)
```

### Step 3: COM TX main function fires at period boundary

```c
// Com.c — Com_MainFunctionTx()
Com_TxCounter[0]++;  // increments each tick
if (Com_TxCounter[0] >= COM_TXPDU_01_PERIOD) {  // 100 >= 100
    Com_TxCounter[0] = 0;  // reset counter
    PduInfoType pduInfo = { Com_TxPduBuffer[0], 4 };  // 4 bytes used
    PduR_ComTransmit(COM_TXPDU_01_ID, &pduInfo);
}
```

### Step 4: PduR routes COM PDU ID to CanIf PDU ID

```c
// PduR.c — PduR_ComTransmit()
// TX routing table: {srcPduId=0, destPduId=0}
// COM_TXPDU_01_ID (0) → CANIF_TXPDU_01_ID (0)
CanIf_Transmit(CANIF_TXPDU_01_ID, pduInfoPtr);
```

### Step 5: CanIf stores frame in TX buffer

```c
// CanIf.c — CanIf_Transmit()
memcpy(CanIf_TxBuffer[0].data, pduInfoPtr->SduDataPtr, pduInfoPtr->SduLength);
CanIf_TxBuffer[0].length  = pduInfoPtr->SduLength;
CanIf_TxBuffer[0].pending = TRUE;
```

### Step 6: CanIf main function processes TX buffer and fires confirmation

```c
// CanIf.c — CanIf_MainFunction()
if (CanIf_TxBuffer[0].pending == TRUE) {
    CanIf_TxBuffer[0].pending = FALSE;
    PduR_CanIfTxConfirmation(CANIF_TXPDU_01_ID, E_OK);
}
```

### Step 7: PduR routes confirmation back to COM

```c
// PduR.c — PduR_CanIfTxConfirmation()
// CANIF_TXPDU_01_ID (0) → COM_TXPDU_01_ID (0)
Com_TxConfirmation(COM_TXPDU_01_ID, E_OK);
```

### Step 8: COM clears TX pending flag

```c
// Com.c — Com_TxConfirmation()
Com_TxPendingFlag[0]  = FALSE;
Com_TxConfirmFlag[0]  = TRUE;
Demo_Log("COM", "TxConfirmation for TxPdu_01: E_OK");
```

---

## 3. RX Path — Step-by-Step / 接收路径详解

### Step 1: External frame injection (simulated CAN bus)

```c
// main.c — Scenario 3
uint8 rxData[8] = { 0x01, 0x1E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
PduInfoType rxPdu = { rxData, 8 };
CanIf_RxIndication(CANIF_RXPDU_01_ID, &rxPdu);
// DoorState = 0x01 (1), Temperature = 0x1E (30)
```

### Step 2: CanIf validates and forwards to PduR

```c
// CanIf.c — CanIf_RxIndication()
// Validate: rxPduId (0) < CANIF_NUM_RX_PDUS (1) ✓
PduR_CanIfRxIndication(CANIF_RXPDU_01_ID, pduInfoPtr);
```

### Step 3: PduR routes CanIf PDU ID to COM PDU ID

```c
// PduR.c — PduR_CanIfRxIndication()
// RX routing table: {srcPduId=0, destPduId=0}
// CANIF_RXPDU_01_ID (0) → COM_RXPDU_01_ID (0)
Com_RxIndication(COM_RXPDU_01_ID, pduInfoPtr);
```

### Step 4: COM copies data to RX buffer and resets timeout counter

```c
// Com.c — Com_RxIndication()
memcpy(Com_RxPduBuffer[0], pduInfoPtr->SduDataPtr, pduInfoPtr->SduLength);
Com_RxTimeoutCounter[0] = 0;   // reset timeout counter
Com_RxTimeoutActive[0]  = FALSE; // allow next timeout to fire
```

### Step 5: Application reads signal values

```c
// App.c — App_MainFunction()
uint8 doorState = 0, temperature = 0;
Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE,  &doorState);   // = 0x01
Com_ReceiveSignal(COM_SIGNAL_TEMPERATURE, &temperature); // = 0x1E = 30
```

### Step 6: COM extracts signal from RX buffer

```c
// Com.c — Com_ReceiveSignal()
// Signal config: pduId=0, byteOffset=0, byteLength=1, isTx=FALSE
*(uint8*)signalDataPtr = Com_RxPduBuffer[0][0];  // = 0x01
```

---

## 4. Periodic TX Mechanism / 周期性发送机制

The periodic TX mechanism uses a per-PDU tick counter that increments each time `Com_MainFunctionTx` is called.

```
Tick:    1    2    3   ...  99   100  101  ...  199  200
Counter: 1    2    3   ...  99   100→0  1  ...   99  100→0
TX:      -    -    -   ...   -    ✓    -  ...    -    ✓
```

**Key properties:**
- Counter starts at 0 after `Com_Init`
- Counter increments before comparison (so first TX at tick = period)
- Counter resets to 0 after TX fires (not to 1)
- Multiple periodic PDUs have independent counters

> **中文注释：** 周期计数器在每次 MainFunctionTx 调用时递增，达到周期值时触发发送并清零，各 PDU 计数器独立。

```
Com_TxCounter[pduId]++
if (Com_TxCounter[pduId] >= period) {
    Com_TxCounter[pduId] = 0;
    // transmit
}
```

---

## 5. Event TX Mechanism / 事件触发发送机制

Event-triggered TX uses a per-PDU pending flag instead of a timer.

```
Tick 49:  App writes EventSignal → TxPendingFlag[1] = TRUE
Tick 50:  Com_MainFunctionTx() sees TxPendingFlag[1] == TRUE
          → calls PduR_ComTransmit(COM_TXPDU_02_ID, ...)
          → TxPendingFlag[1] = FALSE (cleared after transmit)
Tick 51:  TxPendingFlag[1] == FALSE → no TX
```

**Key properties:**
- Flag is set by `Com_SendSignal` for event-triggered PDUs
- Flag is cleared by `Com_MainFunctionTx` after calling PduR
- If `Com_SendSignal` is called multiple times before `Com_MainFunctionTx`, only one TX occurs (flag is already set)
- TxPdu_01 (periodic) does NOT use the pending flag mechanism

> **中文注释：** 事件触发发送通过 pending 标志位实现，多次写信号只触发一次发送，避免重复发送。

---

## 6. Timeout Detection Mechanism / 超时检测机制

The RX timeout mechanism uses a per-PDU counter that increments each tick without a new RX indication.

```
State machine for RxPdu_01 timeout:

  ┌─────────────────────────────────────────────────────────┐
  │                    NORMAL state                          │
  │  RxTimeoutCounter[0] increments each tick               │
  │  RxTimeoutActive[0] = FALSE                             │
  └──────────────────────┬──────────────────────────────────┘
                         │ counter > 300
                         ▼
  ┌─────────────────────────────────────────────────────────┐
  │                   TIMEOUT state                          │
  │  Det_ReportError(DET_E_TIMEOUT) — fires ONCE            │
  │  Demo_Log("COM", "RxPdu_01 timeout!")                   │
  │  RxTimeoutActive[0] = TRUE  (prevents repeated fires)   │
  └──────────────────────┬──────────────────────────────────┘
                         │ Com_RxIndication() called
                         ▼
  ┌─────────────────────────────────────────────────────────┐
  │                    RESET state                           │
  │  RxTimeoutCounter[0] = 0                                │
  │  RxTimeoutActive[0] = FALSE                             │
  └─────────────────────────────────────────────────────────┘
```

**Tick-by-tick example:**

| Tick | Counter | Active | Action |
|------|---------|--------|--------|
| 1 | 1 | FALSE | — |
| 100 | 100 | FALSE | — |
| 200 | 200 | FALSE | — |
| 300 | 300 | FALSE | — (300 == threshold, not yet exceeded) |
| 301 | 301 | TRUE | DET error fired, log written |
| 302 | 302 | TRUE | — (active flag suppresses repeat) |
| 310 | 310 | TRUE | — |
| 310+RX | 0 | FALSE | Counter reset by RxIndication |
| 311 | 1 | FALSE | — (fresh start) |

> **中文注释：** 超时计数器超过阈值（严格大于 300）时触发一次超时事件，`RxTimeoutActive` 标志防止重复触发，收到新数据后重置。

---

## 7. Data Integrity Through the Stack / 数据完整性保证

### TX Data Integrity

The signal value written by the application shall appear unchanged in the CanIf TX buffer:

```
App writes: VehicleSpeed = 160 (0x00A0)
COM packs:  TxPduBuffer[0][0] = 0xA0, TxPduBuffer[0][1] = 0x00
PduR passes: same pointer, no copy
CanIf stores: TxBuffer[0].data[0] = 0xA0, data[1] = 0x00
```

No layer modifies the PDU data content — only the PDU ID is translated by PduR.

### RX Data Integrity

The bytes injected via `CanIf_RxIndication` shall appear unchanged when read via `Com_ReceiveSignal`:

```
Injected: rxData[0] = 0x01, rxData[1] = 0x1E
COM copies: RxPduBuffer[0][0] = 0x01, RxPduBuffer[0][1] = 0x1E
App reads: DoorState = 0x01, Temperature = 0x1E
```

> **中文注释：** 数据在各层传递时不被修改，PduR 只翻译 PDU ID，不修改数据内容，保证端到端数据完整性。
