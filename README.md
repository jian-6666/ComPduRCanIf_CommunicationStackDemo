# ComPduRCanIf_CommunicationStackDemo

A self-contained, pure-C simulation of the AUTOSAR communication stack middleware layers:
**Application → COM → PduR → CanIf**

Designed for learning, demonstration, and interview discussion. No AUTOSAR toolchain required — builds with standard GCC on Linux, Windows, or macOS.

> **中文简介：** 纯 C 实现的简化版 AUTOSAR 通信栈演示项目，涵盖 COM、PduR、CanIf 三层中间件，支持周期发送、事件发送、接收解包、超时检测和错误处理，适合学习、演示和面试展示。

---

## Features

- Full TX path: `App_SendSignal` → COM packing → PduR routing → CanIf TX buffer → TxConfirmation callback
- Full RX path: `CanIf_RxIndication` → PduR routing → COM unpacking → `App_ReceiveSignal`
- Periodic TX: TxPdu_01 (VehicleSpeed + EngineSpeed) fires every 100 ticks
- Event TX: TxPdu_02 (EventSignal) fires immediately on signal write
- RX timeout detection: fires DET error after 300 ticks without reception
- DET (Default Error Tracer): all layers report invalid IDs, NULL pointers, and uninit calls
- Tick-stamped logging: `[TICK 0100][COM] ...` format throughout
- Dual build system: GNU Make and CMake
- 33 unit tests across 5 test files

---

## Project Structure

```
ComPduRCanIf_CommunicationStackDemo/
├── src/                    # C source files
│   ├── main.c              # Entry point — 5 demo scenarios
│   ├── App.c               # Application layer
│   ├── Com.c               # COM: signal packing, TX scheduling, RX timeout
│   ├── PduR.c              # PduR: static PDU routing table
│   ├── CanIf.c             # CanIf: CAN bus abstraction (simulated)
│   ├── Det.c               # Default Error Tracer
│   ├── Demo_Log.c          # Tick-stamped logging
│   └── Demo_Config.c       # Static signal/PDU/routing config tables
├── inc/                    # Public header files
│   ├── Platform_Types.h    # uint8, uint16, uint32, boolean
│   ├── Std_Types.h         # Std_ReturnType, E_OK, PduInfoType
│   ├── Demo_Types.h        # Det_ErrorType, module IDs, error codes
│   ├── App.h, Com.h, PduR.h, CanIf.h, Det.h, Demo_Log.h, Demo_Config.h
├── config/                 # Compile-time configuration
│   ├── Com_Cfg.h           # Signal IDs, PDU IDs, TX period, RX timeout
│   ├── PduR_Cfg.h          # Routing table sizes
│   ├── CanIf_Cfg.h         # CanIf PDU IDs
│   └── Demo_Cfg.h          # Tick period, PDU max length
├── test/                   # Unit test suite
│   ├── test_main.c         # Test runner
│   ├── test_tx_path.c      # TX path integration tests
│   ├── test_rx_path.c      # RX path integration tests
│   ├── test_timeout.c      # RX timeout tests
│   ├── test_invalid_id.c   # DET error / invalid input tests
│   └── test_periodic_tx.c  # Periodic TX timing tests
├── scripts/
│   ├── run_demo.sh         # Linux/macOS build + run script
│   ├── run_demo.bat        # Windows build + run script
│   └── sample_scenarios.txt# Annotated expected output
├── docs/                   # Documentation (see below)
├── Makefile
└── CMakeLists.txt
```

---

## Signal and PDU Mapping

| Signal        | Type   | PDU        | Byte Offset | Direction | Trigger              |
|---------------|--------|------------|-------------|-----------|----------------------|
| VehicleSpeed  | uint16 | TxPdu_01   | 0–1         | TX        | Periodic (100 ticks) |
| EngineSpeed   | uint16 | TxPdu_01   | 2–3         | TX        | Periodic (100 ticks) |
| EventSignal   | uint8  | TxPdu_02   | 0           | TX        | Event-triggered      |
| DoorState     | uint8  | RxPdu_01   | 0           | RX        | On reception         |
| Temperature   | uint8  | RxPdu_01   | 1           | RX        | On reception         |

RxPdu_01 timeout threshold: **300 ticks**

---

## Quick Start

### Prerequisites

- GCC (any version supporting C11) — `gcc --version`
- GNU Make — `make --version`
- Or CMake 3.10+ — `cmake --version`

### 3-Step Build and Run

```bash
# 1. Enter project directory
cd ComPduRCanIf_CommunicationStackDemo

# 2. Build
make

# 3. Run all 5 demo scenarios
make demo
```

### Run Tests

```bash
make test
```

Expected: `All 33 tests passed.`

---

## Build Commands

### GNU Make (Linux / macOS / Windows with MinGW)

```bash
make          # Build demo executable
make demo     # Build and run all 5 scenarios
make test     # Build and run test suite
make clean    # Remove build artifacts
```

### CMake (cross-platform)

```bash
cmake -B build
cmake --build build
./build/ComPduRCanIf_Demo        # Run demo
ctest --test-dir build           # Run tests
```

### Windows (CMD, no Make)

```cmd
scripts\run_demo.bat
```

### Run a single scenario

```bash
./ComPduRCanIf_Demo 3    # Run only Scenario 3 (RX path)
```

---

## Demo Scenarios

| # | Name | Description |
|---|------|-------------|
| 1 | Periodic TX | TxPdu_01 fires at ticks 100 and 200 |
| 2 | Event TX | TxPdu_02 fires immediately when EventSignal is written |
| 3 | RX Path | Inject RxPdu_01 frame; verify DoorState and Temperature extracted |
| 4 | RX Timeout | No RX for 310 ticks; timeout log fires at tick 301 |
| 5 | Error Handling | Invalid PDU IDs and NULL pointers trigger DET errors |

---

## Example Output

```
============================================================
  ComPduRCanIf_CommunicationStackDemo
  Simplified AUTOSAR Communication Stack Demo
============================================================

========================================
  Scenario 1: Periodic TX Demo
  TxPdu_01 (VehicleSpeed+EngineSpeed) fires every 100 ticks
========================================

[TICK 0100][COM] TxPdu_01 periodic TX triggered (counter=100, period=100)
[TICK 0100][COM] Packing signal VehicleSpeed (id=0) -> TxPdu_01 offset=0 len=2
[TICK 0100][COM] Packing signal EngineSpeed (id=1) -> TxPdu_01 offset=2 len=2
[TICK 0100][PDUR] TX route: COM PDU 0 -> CanIf PDU 0
[TICK 0100][CANIF] Transmit PDU 0, length=4, data: 78 00 64 00 00 00 00 00
[TICK 0100][CANIF] TxConfirmation PDU 0: E_OK
[TICK 0100][COM] TxConfirmation for TxPdu_01 (id=0): E_OK

[TICK 0200][COM] TxPdu_01 periodic TX triggered (counter=100, period=100)
...

========================================
  Scenario 4: RX Timeout Demo
  No RX injection — timeout expected after 300 ticks
========================================

[TICK 0301][COM] RX timeout detected for RxPdu_01 (id=0), counter=301
```

---

## Documentation

| File | Contents |
|------|----------|
| [01_Project_Overview.md](docs/01_Project_Overview.md) | Architecture, goals, module summary |
| [02_Requirements.md](docs/02_Requirements.md) | Functional and non-functional requirements |
| [03_Architecture_Design.md](docs/03_Architecture_Design.md) | Module responsibilities, call flows |
| [04_DataFlow_Design.md](docs/04_DataFlow_Design.md) | TX/RX path diagrams, signal-PDU mapping |
| [05_Interface_Specification.md](docs/05_Interface_Specification.md) | API reference for all modules |
| [06_Operation_Guide.md](docs/06_Operation_Guide.md) | Build, run, configure, troubleshoot |
| [07_User_Manual.md](docs/07_User_Manual.md) | Quick start, FAQ, scenario guide |
| [08_Test_Specification.md](docs/08_Test_Specification.md) | Test plan, test cases, pass criteria |
| [09_Interview_Talking_Points.md](docs/09_Interview_Talking_Points.md) | AUTOSAR concepts for interview discussion |

---

## Architecture Overview

```
┌─────────────────────────────────────┐
│         Application (App)           │
│  Com_SendSignal / Com_ReceiveSignal  │
└──────────────┬──────────────────────┘
               │
┌──────────────▼──────────────────────┐
│              COM                    │
│  Signal packing/unpacking           │
│  Periodic + event TX scheduling     │
│  RX timeout monitoring              │
└──────────────┬──────────────────────┘
               │ PduR_ComTransmit / Com_RxIndication
┌──────────────▼──────────────────────┐
│              PduR                   │
│  Static routing table               │
│  COM PDU ID ↔ CanIf PDU ID          │
└──────────────┬──────────────────────┘
               │ CanIf_Transmit / PduR_CanIfRxIndication
┌──────────────▼──────────────────────┐
│              CanIf                  │
│  TX buffer + TxConfirmation         │
│  RxIndication (simulated bus)       │
└─────────────────────────────────────┘
```

---

## License

MIT — free to use, modify, and distribute.
