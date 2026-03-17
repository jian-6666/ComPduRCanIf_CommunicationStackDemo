# 03 Architecture Design
# ComPduRCanIf_CommunicationStackDemo — 架构设计

## 1. Architectural Overview / 架构概述

The project implements a four-layer communication stack inspired by the AUTOSAR Basic Software (BSW) communication cluster. Each layer has a single, well-defined responsibility and communicates only with its immediate neighbors through published APIs.

> **中文注释：** 项目采用四层架构，每层职责单一，仅通过公开 API 与相邻层通信，符合 AUTOSAR BSW 通信集群的设计理念。

```
┌─────────────────────────────────────────────────────────────────┐
│                    Application Layer (App)                       │
│  Responsibility: Business logic, signal value generation         │
│  Knows about: Signal IDs only                                    │
│  Does NOT know about: PDU IDs, routing, CAN frames              │
└──────────────────────────┬──────────────────────────────────────┘
                           │ Com_SendSignal()
                           │ Com_ReceiveSignal()
┌──────────────────────────▼──────────────────────────────────────┐
│                      COM Layer (Com)                              │
│  Responsibility: Signal ↔ PDU mapping, TX scheduling, RX timeout│
│  Knows about: Signal descriptors, PDU buffers, TX timers        │
│  Does NOT know about: CanIf PDU IDs, CAN bus details            │
└──────────────────────────┬──────────────────────────────────────┘
                           │ PduR_ComTransmit()
                           │ [callback] Com_RxIndication()
                           │ [callback] Com_TxConfirmation()
┌──────────────────────────▼──────────────────────────────────────┐
│                     PduR Layer (PduR)                             │
│  Responsibility: Static PDU ID translation between COM and CanIf │
│  Knows about: TX routing table, RX routing table                 │
│  Does NOT know about: Signal semantics, CAN hardware             │
└──────────────────────────┬──────────────────────────────────────┘
                           │ CanIf_Transmit()
                           │ [callback] PduR_CanIfRxIndication()
                           │ [callback] PduR_CanIfTxConfirmation()
┌──────────────────────────▼──────────────────────────────────────┐
│                    CanIf Layer (CanIf)                            │
│  Responsibility: CAN bus abstraction, TX buffering, RX dispatch  │
│  Knows about: CAN PDU IDs, TX buffer slots                       │
│  Does NOT know about: Signal semantics, COM PDU IDs              │
└─────────────────────────────────────────────────────────────────┘
                           │
                    [Simulated CAN Bus]
```

---

## 2. Module Responsibilities / 模块职责

### 2.1 Application Layer (App)

**Files:** `src/App.c`, `inc/App.h`

| Responsibility | Detail |
|----------------|--------|
| Signal generation | Computes VehicleSpeed and EngineSpeed from tick counter |
| Event triggering | Writes EventSignal at tick 50 to trigger event TX |
| Signal reading | Reads DoorState and Temperature from COM each tick |
| Change detection | Logs signal values only when they change |

The Application layer is the only layer that understands signal semantics (what "VehicleSpeed" means). It accesses the stack exclusively through `Com_SendSignal` and `Com_ReceiveSignal`.

> **中文注释：** App 层是唯一理解信号语义的层，通过 COM API 读写信号，不直接访问 PduR 或 CanIf。

### 2.2 COM Layer (Com)

**Files:** `src/Com.c`, `inc/Com.h`, `config/Com_Cfg.h`

| Responsibility | Detail |
|----------------|--------|
| Signal packing | Writes signal bytes into TX PDU buffer at configured offset |
| Signal unpacking | Reads signal bytes from RX PDU buffer at configured offset |
| Periodic TX scheduling | Increments TX counter; calls PduR when counter reaches period |
| Event TX scheduling | Sets TX_PENDING flag; calls PduR on next MainFunctionTx |
| RX timeout monitoring | Increments timeout counter; fires DET error at threshold |
| TX confirmation handling | Clears TX_PENDING flag; logs result |

Internal state arrays (indexed by PDU ID):
- `Com_TxPduBuffer[2][8]` — packed TX PDU bytes
- `Com_RxPduBuffer[1][8]` — received RX PDU bytes
- `Com_TxCounter[2]` — tick counter for periodic TX
- `Com_TxPendingFlag[2]` — set when event TX is needed
- `Com_TxConfirmFlag[2]` — set when TxConfirmation received
- `Com_RxTimeoutCounter[1]` — ticks since last RxIndication
- `Com_RxTimeoutActive[1]` — prevents repeated timeout fires

### 2.3 PduR Layer (PduR)

**Files:** `src/PduR.c`, `inc/PduR.h`, `config/PduR_Cfg.h`

| Responsibility | Detail |
|----------------|--------|
| TX routing | Maps COM PDU ID → CanIf PDU ID, calls CanIf_Transmit |
| RX routing | Maps CanIf PDU ID → COM PDU ID, calls Com_RxIndication |
| TX confirmation routing | Maps CanIf PDU ID → COM PDU ID, calls Com_TxConfirmation |
| Error reporting | Reports DET error for unmapped PDU IDs |

The PduR routing table is a compile-time constant — no dynamic routing is supported. This mirrors the AUTOSAR concept of "pre-compile configuration."

> **中文注释：** PduR 路由表是编译期常量，体现了 AUTOSAR 预编译配置的概念，运行时不支持动态路由。

### 2.4 CanIf Layer (CanIf)

**Files:** `src/CanIf.c`, `inc/CanIf.h`, `config/CanIf_Cfg.h`

| Responsibility | Detail |
|----------------|--------|
| TX buffering | Stores PDU data in `CanIf_TxBuffer[2]` with pending flag |
| TX confirmation | Calls `PduR_CanIfTxConfirmation` during `CanIf_MainFunction` |
| RX dispatch | Forwards received PDU to `PduR_CanIfRxIndication` immediately |
| Error reporting | Reports DET error for invalid PDU IDs and NULL pointers |

The "CAN bus" is simulated: `CanIf_Transmit` stores the frame in a buffer, and `CanIf_MainFunction` processes it in the next tick (simulating bus transmission latency of one tick).

### 2.5 DET (Default Error Tracer)

**Files:** `src/Det.c`, `inc/Det.h`

Single-slot error buffer. All layers call `Det_ReportError` on invalid inputs. Tests use `Det_GetLastError` and `Det_HasError` to assert error conditions.

### 2.6 Demo_Log

**Files:** `src/Demo_Log.c`, `inc/Demo_Log.h`

Timestamped logging to stdout. Format: `[TICK XXXX][MODULE] message`. All layers use this for trace output.

---

## 3. Dependency Diagram / 依赖关系图

```
                    ┌──────────────┐
                    │     App      │
                    └──────┬───────┘
                           │ uses
                    ┌──────▼───────┐
                    │     Com      │◄──────────────────────┐
                    └──────┬───────┘                       │
                           │ uses                          │ callbacks
                    ┌──────▼───────┐                       │
                    │     PduR     │───────────────────────►│
                    └──────┬───────┘                       │
                           │ uses                          │ callbacks
                    ┌──────▼───────┐                       │
                    │    CanIf     │───────────────────────►│
                    └──────┬───────┘
                           │ uses (all layers)
              ┌────────────┼────────────┐
              │            │            │
       ┌──────▼──┐  ┌──────▼──┐  ┌─────▼────┐
       │   Det   │  │Demo_Log │  │Std_Types │
       └─────────┘  └─────────┘  └──────────┘
```

**Dependency rules (enforced by include structure):**
- App → Com only (no PduR, no CanIf)
- Com → PduR only (no CanIf direct calls)
- PduR → CanIf and Com (callbacks only)
- CanIf → PduR (callbacks only)
- All layers → Det, Demo_Log, Std_Types, Platform_Types

> **中文注释：** 依赖方向严格单向，App 只依赖 COM，COM 只依赖 PduR，避免循环依赖。回调函数（TxConfirmation、RxIndication）是向上层传递信息的唯一机制。

---

## 4. TX Call Flow / 发送调用流程

### 4.1 Periodic TX (TxPdu_01 at tick 100)

```
Tick 100:
  Stack_RunTick(100)
    ├─ App_MainFunction(100)
    │    └─ Com_SendSignal(VEHICLE_SPEED, &120)
    │         └─ packs bytes 0-1 of TxPdu_01 buffer
    │    └─ Com_SendSignal(ENGINE_SPEED, &3000)
    │         └─ packs bytes 2-3 of TxPdu_01 buffer
    │
    ├─ Com_MainFunctionTx()
    │    └─ TxCounter[0]++ → 100 == period(100) → fire!
    │         └─ PduR_ComTransmit(COM_TXPDU_01_ID, &pduInfo)
    │              └─ lookup: COM_TXPDU_01_ID → CANIF_TXPDU_01_ID
    │                   └─ CanIf_Transmit(CANIF_TXPDU_01_ID, &pduInfo)
    │                        └─ copy data to TxBuffer[0], set pending=TRUE
    │
    ├─ Com_MainFunctionRx()
    │    └─ RxTimeoutCounter[0]++ (no indication received)
    │
    └─ CanIf_MainFunction()
         └─ TxBuffer[0].pending == TRUE
              └─ PduR_CanIfTxConfirmation(CANIF_TXPDU_01_ID, E_OK)
                   └─ lookup: CANIF_TXPDU_01_ID → COM_TXPDU_01_ID
                        └─ Com_TxConfirmation(COM_TXPDU_01_ID, E_OK)
                             └─ clear TxPendingFlag[0], set TxConfirmFlag[0]
```

### 4.2 Event TX (TxPdu_02 at tick 50)

```
Tick 50:
  App_MainFunction(50)
    └─ Com_SendSignal(EVENT_SIGNAL, &0xA5)
         └─ packs byte 0 of TxPdu_02 buffer
         └─ sets TxPendingFlag[1] = TRUE  ← event-triggered!

  Com_MainFunctionTx()
    └─ TxPendingFlag[1] == TRUE → fire immediately!
         └─ PduR_ComTransmit(COM_TXPDU_02_ID, &pduInfo)
              └─ CanIf_Transmit(CANIF_TXPDU_02_ID, &pduInfo)
                   └─ TxBuffer[1].pending = TRUE

  CanIf_MainFunction()
    └─ TxBuffer[1].pending == TRUE
         └─ PduR_CanIfTxConfirmation(CANIF_TXPDU_02_ID, E_OK)
              └─ Com_TxConfirmation(COM_TXPDU_02_ID, E_OK)
                   └─ clear TxPendingFlag[1]
```

---

## 5. RX Call Flow / 接收调用流程

### 5.1 Normal RX (frame injected at tick 10)

```
Tick 10 (external injection):
  CanIf_RxIndication(CANIF_RXPDU_01_ID, &{data=[0x01,0x1E,...], len=8})
    └─ validate PDU ID (0 < CANIF_NUM_RX_PDUS=1) ✓
         └─ PduR_CanIfRxIndication(CANIF_RXPDU_01_ID, &pduInfo)
              └─ lookup: CANIF_RXPDU_01_ID → COM_RXPDU_01_ID
                   └─ Com_RxIndication(COM_RXPDU_01_ID, &pduInfo)
                        └─ memcpy data to RxPduBuffer[0]
                        └─ RxTimeoutCounter[0] = 0  ← reset!

Later (any tick):
  App_MainFunction()
    └─ Com_ReceiveSignal(DOOR_STATE, &val)
         └─ val = RxPduBuffer[0][0] = 0x01
    └─ Com_ReceiveSignal(TEMPERATURE, &val)
         └─ val = RxPduBuffer[0][1] = 0x1E (30 decimal)
```

### 5.2 RX Timeout (no frame for 301 ticks)

```
Ticks 1–300:
  Com_MainFunctionRx()
    └─ RxTimeoutCounter[0]++ (1, 2, ..., 300)
    └─ 300 == threshold(300) → NOT yet (counter must EXCEED threshold)

Tick 301:
  Com_MainFunctionRx()
    └─ RxTimeoutCounter[0]++ → 301 > 300 → TIMEOUT!
         └─ Demo_Log("COM", "RxPdu_01 timeout!")
         └─ Det_ReportError(COM_MODULE_ID, 0, apiId, DET_E_TIMEOUT)
         └─ RxTimeoutActive[0] = TRUE  ← prevents repeated fires
```

---

## 6. Layering Rationale / 分层设计理由

### Why COM exists / COM 层存在的理由

Without COM, the application would need to manually pack signal bytes into PDU buffers and manage TX timers. COM centralizes this logic, allowing the application to work purely with named signals and their values.

> **中文注释：** COM 层将信号打包逻辑和发送调度集中管理，应用层只需关心信号值，无需了解字节布局。

### Why PduR exists / PduR 层存在的理由

Without PduR, COM would need to call CanIf directly using CanIf's PDU ID space. This creates a tight coupling: changing CanIf PDU IDs would require modifying COM. PduR acts as an indirection layer — COM and CanIf each use their own ID spaces, and PduR translates between them.

In real AUTOSAR systems, PduR also supports routing to multiple destinations (e.g., CAN + LIN simultaneously) and protocol conversion (e.g., TP segmentation). This demo implements the simplest case: 1-to-1 routing.

> **中文注释：** PduR 解耦了 COM 和 CanIf 的 PDU ID 空间，实际 AUTOSAR 中 PduR 还支持一对多路由和协议转换。

### Why CanIf exists / CanIf 层存在的理由

Without CanIf, PduR would call CAN driver functions directly. CanIf abstracts the CAN hardware: PduR doesn't need to know whether the underlying bus is CAN 2.0, CAN FD, or a simulation. In this demo, CanIf simulates the bus with an in-memory TX buffer.

> **中文注释：** CanIf 抽象了 CAN 硬件，PduR 无需关心底层是 CAN 2.0、CAN FD 还是仿真总线。

---

## 7. Scheduling Architecture / 调度架构

The main loop uses a simple tick-based scheduler with no OS or RTOS:

```c
for (tick = 1; tick <= MAX_TICKS; tick++) {
    Demo_SetTick(tick);           // update log timestamp
    Det_SetCurrentTick(tick);     // update DET timestamp
    App_MainFunction(tick);       // application logic
    Com_MainFunctionTx();         // COM TX scheduling
    Com_MainFunctionRx();         // COM RX timeout monitoring
    CanIf_MainFunction();         // CanIf TX confirmation processing
}
```

This mirrors the AUTOSAR `SchM` (Schedule Manager) pattern where each BSW module has a `_MainFunction` called at a fixed rate. The ordering ensures:
1. Application writes signals before COM processes them
2. COM transmits before CanIf confirms (within the same tick)
3. CanIf confirmation reaches COM before the next App cycle

> **中文注释：** 调度顺序确保：App 先写信号，COM 再处理发送，CanIf 最后处理确认，与 AUTOSAR SchM 的调度模式一致。
