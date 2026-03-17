# 01 Project Overview
# ComPduRCanIf_CommunicationStackDemo — 项目概述

## 1. Background / 项目背景

Modern automotive ECUs (Electronic Control Units) rely on a standardized software architecture defined by **AUTOSAR** (AUTomotive Open System ARchitecture). Within AUTOSAR, the communication stack is one of the most critical subsystems — it governs how application-level data (signals) is packaged, routed, and transmitted over physical buses such as CAN.

> **中文注释：** AUTOSAR 是汽车行业的软件架构标准，通信栈负责将应用层信号打包成 PDU（协议数据单元）并通过 CAN 总线发送。

This project, **ComPduRCanIf_CommunicationStackDemo**, is a self-contained, pure-C implementation of the AUTOSAR communication stack's three core middleware modules:

| Module | Full Name | Role |
|--------|-----------|------|
| **COM** | Communication Manager | Signal packing/unpacking, TX scheduling |
| **PduR** | PDU Router | Static routing between COM and CanIf |
| **CanIf** | CAN Interface | CAN bus abstraction, TX/RX buffering |

The project is designed to run on any host machine (Linux, Windows, macOS) with no external dependencies beyond a C11-capable compiler.

---

## 2. Project Goals / 项目目标

1. **Faithful AUTOSAR layering** — each module has clearly defined responsibilities and communicates only through its published API, mirroring real ECU software structure.
2. **Deterministic, tick-driven simulation** — no OS, no threads, no timers; the entire stack advances one tick at a time, making behavior fully reproducible.
3. **Full signal-to-frame traceability** — every signal value written by the application can be traced through PDU packing, routing, and CAN frame transmission.
4. **Testability** — each layer is independently unit-testable; a comprehensive test suite covers TX path, RX path, timeout detection, and error handling.
5. **Learning and interview readiness** — the codebase is annotated and structured to serve as a reference for explaining AUTOSAR communication concepts.

> **中文注释：** 项目目标是忠实还原 AUTOSAR 分层架构，支持确定性仿真，并提供完整的测试套件，适合学习和面试展示。

---

## 3. Module Composition / 模块组成

```
ComPduRCanIf_CommunicationStackDemo/
├── src/                  # Source files (C implementation)
│   ├── App.c             # Application layer — drives signals
│   ├── Com.c             # COM layer — signal packing, TX scheduling
│   ├── PduR.c            # PduR layer — static PDU routing
│   ├── CanIf.c           # CanIf layer — CAN bus abstraction
│   ├── Det.c             # Default Error Tracer
│   ├── Demo_Log.c        # Timestamped logging utility
│   ├── Demo_Config.c     # Static configuration tables
│   └── main.c            # Entry point — 5 demo scenarios
├── inc/                  # Public header files
│   ├── App.h, Com.h, PduR.h, CanIf.h, Det.h, Demo_Log.h
│   ├── Std_Types.h       # Std_ReturnType, PduInfoType, PduIdType
│   ├── Platform_Types.h  # uint8, uint16, uint32, boolean
│   └── Demo_Types.h      # Det_ErrorType, module IDs, error codes
├── config/               # Compile-time configuration headers
│   ├── Com_Cfg.h         # Signal IDs, PDU IDs, timing thresholds
│   ├── PduR_Cfg.h        # Routing table sizes
│   ├── CanIf_Cfg.h       # CanIf PDU IDs
│   └── Demo_Cfg.h        # Tick period, scenario count
├── test/                 # Unit test suite
│   ├── test_tx_path.c    # TX path integration tests
│   ├── test_rx_path.c    # RX path integration tests
│   ├── test_timeout.c    # RX timeout detection tests
│   ├── test_periodic_tx.c# Periodic TX timing tests
│   ├── test_invalid_id.c # DET error / invalid input tests
│   └── test_main.c       # Test runner entry point
├── scripts/              # Helper scripts
│   ├── run_demo.sh        # Linux/macOS run script
│   └── run_demo.bat       # Windows run script
├── Makefile              # GNU Make build file
└── CMakeLists.txt        # CMake build file
```

> **中文注释：** 项目结构清晰，`src/` 存放实现，`inc/` 存放头文件，`config/` 存放编译期配置，`test/` 存放测试用例。

---

## 4. Typical Communication Path / 典型通信路径

The following diagram shows the complete path from application signal write to CAN frame transmission (TX path), and from CAN frame reception to application signal read (RX path).

```
┌─────────────────────────────────────────────────────────────────┐
│                     Application Layer (App)                      │
│                                                                   │
│  App_MainFunction()                                               │
│    ├─ Com_SendSignal(VEHICLE_SPEED, &val)  ──► TX path ──►       │
│    ├─ Com_SendSignal(ENGINE_SPEED,  &val)  ──► TX path ──►       │
│    ├─ Com_SendSignal(EVENT_SIGNAL,  &val)  ──► TX path ──►       │
│    └─ Com_ReceiveSignal(DOOR_STATE, &val)  ◄── RX path ◄──       │
│       Com_ReceiveSignal(TEMPERATURE, &val) ◄── RX path ◄──       │
└──────────────────────────┬──────────────────────────────────────┘
                           │ Com_SendSignal / Com_ReceiveSignal
┌──────────────────────────▼──────────────────────────────────────┐
│                       COM Layer (Com)                             │
│                                                                   │
│  TX: packs signal bytes into PDU buffer, manages TX timers       │
│  RX: extracts signal bytes from PDU buffer, monitors timeouts    │
│                                                                   │
│  Com_MainFunctionTx() ──► PduR_ComTransmit(COM_TXPDU_01, ...)   │
│  Com_RxIndication()   ◄── called by PduR on RX                  │
└──────────────────────────┬──────────────────────────────────────┘
                           │ PduR_ComTransmit / PduR_CanIfRxIndication
┌──────────────────────────▼──────────────────────────────────────┐
│                      PduR Layer (PduR)                            │
│                                                                   │
│  TX: COM_TXPDU_01 ──► CANIF_TXPDU_01  (routing table lookup)    │
│  TX: COM_TXPDU_02 ──► CANIF_TXPDU_02                            │
│  RX: CANIF_RXPDU_01 ──► COM_RXPDU_01                            │
└──────────────────────────┬──────────────────────────────────────┘
                           │ CanIf_Transmit / Com_RxIndication
┌──────────────────────────▼──────────────────────────────────────┐
│                     CanIf Layer (CanIf)                           │
│                                                                   │
│  TX: stores frame in TX buffer, fires TxConfirmation on next     │
│      CanIf_MainFunction() call                                   │
│  RX: CanIf_RxIndication() called externally (simulated bus)     │
└─────────────────────────────────────────────────────────────────┘
```

> **中文注释：** TX 路径：App 写信号 → COM 打包 → PduR 路由 → CanIf 发送。RX 路径：CanIf 接收 → PduR 路由 → COM 解包 → App 读信号。

---

## 5. Signal and PDU Summary / 信号与 PDU 汇总

| Signal | Type | PDU | Byte Offset | Direction | Trigger |
|--------|------|-----|-------------|-----------|---------|
| VehicleSpeed | uint16 | TxPdu_01 | 0–1 | TX | Periodic (100 ticks) |
| EngineSpeed | uint16 | TxPdu_01 | 2–3 | TX | Periodic (100 ticks) |
| EventSignal | uint8 | TxPdu_02 | 0 | TX | Event-triggered |
| DoorState | uint8 | RxPdu_01 | 0 | RX | On reception |
| Temperature | uint8 | RxPdu_01 | 1 | RX | On reception |

> **中文注释：** TxPdu_01 周期性发送（每 100 个 tick），TxPdu_02 事件触发发送，RxPdu_01 接收超时阈值为 300 个 tick。

---

## 6. Key Features / 关键特性

- **Zero external dependencies** — builds with `gcc -std=c11` and nothing else.
- **Dual build system** — supports both GNU Make and CMake.
- **Five demo scenarios** — covers periodic TX, event TX, RX path, RX timeout, and error handling.
- **DET integration** — all layers report errors to the Default Error Tracer with standardized error codes.
- **Comprehensive test suite** — 5 test files, 25+ test cases covering all major behaviors.
- **Human-readable logs** — every stack event is logged with tick-stamped output: `[TICK 0100][COM] TxPdu_01 transmitted`.
- **AUTOSAR-aligned naming** — module IDs, error codes, and API names follow AUTOSAR conventions.

---

## 7. Why This Project Is Useful / 学习与面试价值

### For Learning / 学习价值

- Demonstrates how AUTOSAR's layered architecture separates concerns: the application never touches CAN frames, and CanIf never knows about signals.
- Shows how a static routing table (PduR) decouples two layers that would otherwise need to know each other's ID spaces.
- Illustrates tick-based scheduling — the same pattern used in AUTOSAR's `SchM` (Schedule Manager).
- Provides a concrete example of defensive programming with DET error reporting.

### For Interviews / 面试价值

- Demonstrates hands-on knowledge of AUTOSAR COM/PduR/CanIf without requiring access to a real ECU toolchain.
- The codebase is small enough to explain end-to-end in a 15-minute interview discussion.
- Test suite shows understanding of unit testing, integration testing, and property-based testing concepts.
- Signal-to-PDU mapping, TxConfirmation, and RxIndication are common interview topics for automotive software engineers.

> **中文注释：** 该项目适合作为汽车软件工程师面试的展示项目，涵盖 AUTOSAR 通信栈的核心概念，代码量适中，易于讲解。

---

## 8. Quick Reference / 快速参考

```bash
# Build and run all 5 demo scenarios
cd ComPduRCanIf_CommunicationStackDemo
make demo

# Run only scenario 3 (RX path)
./ComPduRCanIf_Demo 3

# Build and run all tests
make test
```

Expected output format:
```
[TICK 0100][COM] TxPdu_01 periodic TX triggered
[TICK 0100][PDUR] Routing COM_TXPDU_01 -> CANIF_TXPDU_01
[TICK 0100][CANIF] Transmit PDU 0, length=4
[TICK 0100][CANIF] TxConfirmation PDU 0: E_OK
[TICK 0100][COM] TxConfirmation for TxPdu_01: E_OK
```

---

## 9. Project File Count Summary / 项目文件统计

| Category | Files | Description |
|----------|-------|-------------|
| Source (`.c`) | 8 | App, Com, PduR, CanIf, Det, Demo_Log, Demo_Config, main |
| Headers (`.h`) | 10 | Public APIs + Platform/Std types |
| Config headers | 4 | Com_Cfg, PduR_Cfg, CanIf_Cfg, Demo_Cfg |
| Test files | 6 | 5 test suites + test_main runner |
| Build files | 2 | Makefile + CMakeLists.txt |
| Scripts | 3 | run_demo.sh, run_demo.bat, sample_scenarios.txt |
| Documentation | 9 | This docs/ directory |

**Total lines of C code (approximate):** ~1,500 lines  
**Total test cases:** 30+  
**Supported platforms:** Linux, Windows, macOS

> **中文注释：** 项目共约 1500 行 C 代码，30+ 个测试用例，支持三大主流操作系统。
