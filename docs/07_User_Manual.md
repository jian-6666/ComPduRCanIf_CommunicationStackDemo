# 07 User Manual
# ComPduRCanIf_CommunicationStackDemo — 用户手册

## 1. Software Purpose / 软件用途

**ComPduRCanIf_CommunicationStackDemo** is an educational demonstration of the AUTOSAR communication stack architecture. It simulates the three core middleware modules — COM, PduR, and CanIf — that are present in every automotive ECU running AUTOSAR software.

The software runs entirely on a host PC (Linux, Windows, or macOS) with no special hardware required. It produces human-readable log output that traces every step of the communication process, from application signal write to simulated CAN frame transmission and back.

> **中文注释：** 本软件是 AUTOSAR 通信栈的教学演示，在 PC 上运行，无需硬件，通过日志输出展示完整的通信过程。

**This software is intended for:**
- Learning AUTOSAR communication stack concepts
- Interview preparation for automotive software engineering positions
- Understanding signal-to-PDU mapping and PDU routing
- Exploring defensive programming patterns (DET error handling)

---

## 2. Target Audience / 目标用户

| Audience | Background | What They Will Learn |
|----------|-----------|----------------------|
| Automotive SW students | C programming basics | AUTOSAR layering, signal/PDU concepts |
| Embedded SW engineers | C/C++ experience | AUTOSAR COM/PduR/CanIf internals |
| Interview candidates | Any SW background | How to explain AUTOSAR stack in interviews |
| ECU SW architects | AUTOSAR knowledge | Reference implementation for teaching |

---

## 3. Quick Start (3 Steps) / 快速开始（3 步）

### Step 1: Build / 编译

```bash
cd ComPduRCanIf_CommunicationStackDemo
make
```

Expected: `Built: ComPduRCanIf_Demo`

### Step 2: Run / 运行

```bash
./ComPduRCanIf_Demo
```

Expected: Log output for all 5 scenarios, ending with `Demo complete.`

### Step 3: Run Tests / 运行测试

```bash
make test
```

Expected: All test cases show `[PASS]`, final line shows `0 failed`.

> **中文注释：** 三步快速开始：编译 → 运行 → 测试。Windows 用户将 `./ComPduRCanIf_Demo` 替换为 `ComPduRCanIf_Demo.exe`。

---

## 4. Module Descriptions / 模块说明

### Application Layer (App) / 应用层

The Application layer represents the "business logic" of an ECU. In a real vehicle, this might be an engine control algorithm or a body control function. In this demo, it simulates sensor data:

- **VehicleSpeed**: Simulated vehicle speed in km/h, computed as `(tick % 256) + 60`. Ranges from 60 to 315 km/h.
- **EngineSpeed**: Simulated engine RPM, computed as `(tick % 512) + 800`. Ranges from 800 to 1311 RPM.
- **EventSignal**: Written once at tick 50 with value `0xA5` to trigger an event-based transmission.

The App layer reads back **DoorState** and **Temperature** from the COM layer and logs any changes.

> **中文注释：** App 层模拟传感器数据，VehicleSpeed 和 EngineSpeed 每 tick 更新，EventSignal 在 tick 50 触发一次事件发送。

### COM Layer / 通信管理层

The COM (Communication) layer is the signal manager. It:
- Packs signal values into PDU byte arrays (signal → bytes)
- Unpacks received PDU bytes into signal values (bytes → signal)
- Manages periodic TX timers (fires every 100 ticks for TxPdu_01)
- Manages event TX pending flags (fires immediately for TxPdu_02)
- Monitors RX timeout counters (fires DET error after 300 ticks without data)

### PduR Layer / PDU 路由层

The PduR (PDU Router) layer is a pure routing module. It:
- Translates COM PDU IDs to CanIf PDU IDs for TX
- Translates CanIf PDU IDs to COM PDU IDs for RX
- Has no knowledge of signal semantics or CAN hardware details

### CanIf Layer / CAN 接口层

The CanIf (CAN Interface) layer abstracts the CAN bus. It:
- Accepts TX requests from PduR and stores them in a TX buffer
- Simulates CAN bus transmission by processing the buffer in `CanIf_MainFunction`
- Fires TxConfirmation callbacks after "transmitting" each frame
- Accepts RX frame injections via `CanIf_RxIndication`

### DET Module / 默认错误追踪器

The DET (Default Error Tracer) is a diagnostic module. It:
- Stores the most recent error reported by any layer
- Provides `Det_GetLastError` for test assertions
- Logs all errors via `Demo_Log`

---

## 5. Configuration Items Explained / 配置项说明

All configuration is in the `config/` directory. These are compile-time constants.

| File | Constant | Default | Description |
|------|----------|---------|-------------|
| `Com_Cfg.h` | `COM_TXPDU_01_PERIOD` | `100` | Ticks between periodic TX of TxPdu_01 |
| `Com_Cfg.h` | `COM_RXPDU_TIMEOUT_THRESHOLD` | `300` | Ticks without RX before timeout fires |
| `Com_Cfg.h` | `COM_NUM_TX_PDUS` | `2` | Number of TX PDUs managed by COM |
| `Com_Cfg.h` | `COM_NUM_RX_PDUS` | `1` | Number of RX PDUs managed by COM |
| `Com_Cfg.h` | `COM_NUM_SIGNALS` | `5` | Total number of signals |
| `Com_Cfg.h` | `COM_PDU_MAX_LENGTH` | `8` | Maximum PDU payload in bytes |
| `CanIf_Cfg.h` | `CANIF_NUM_TX_PDUS` | `2` | Number of TX PDUs in CanIf |
| `CanIf_Cfg.h` | `CANIF_NUM_RX_PDUS` | `1` | Number of RX PDUs in CanIf |
| `Demo_Cfg.h` | `DEMO_MAX_TICKS` | `400` | Maximum tick count for scenarios |
| `Demo_Cfg.h` | `DEMO_NUM_SCENARIOS` | `5` | Number of demo scenarios |
| `Demo_Cfg.h` | `CANIF_PDU_MAX_LENGTH` | `8` | Maximum CAN frame size in bytes |

> **中文注释：** 修改配置后需重新编译（`make clean && make`）。`COM_TXPDU_01_PERIOD` 控制周期发送频率，`COM_RXPDU_TIMEOUT_THRESHOLD` 控制超时检测灵敏度。

---

## 6. Log Format Explained / 日志格式说明

Every log line follows this format:

```
[TICK XXXX][MODULE] message
```

### Field Descriptions / 字段说明

| Field | Format | Example | Description |
|-------|--------|---------|-------------|
| `TICK XXXX` | 4-digit zero-padded integer | `TICK 0100` | Current simulation tick |
| `MODULE` | Uppercase string | `COM`, `PDUR`, `CANIF`, `APP`, `DET`, `MAIN` | Source module |
| `message` | Free text | `TxPdu_01 periodic TX triggered` | Event description |

### Common Log Messages / 常见日志消息

| Module | Message | Meaning |
|--------|---------|---------|
| `COM` | `TxPdu_01 periodic TX triggered` | Periodic TX fired at tick multiple of 100 |
| `COM` | `TxConfirmation for TxPdu_01: E_OK` | TX confirmed successfully |
| `COM` | `RxPdu_01 timeout!` | No RX data for 300+ ticks |
| `PDUR` | `Routing COM_TXPDU_01 -> CANIF_TXPDU_01` | TX routing lookup succeeded |
| `CANIF` | `Transmit PDU 0, length=4` | Frame stored in TX buffer |
| `CANIF` | `TxConfirmation PDU 0: E_OK` | Frame "transmitted" successfully |
| `DET` | `Error: moduleId=0x00B0 ...` | Error reported by COM layer |
| `APP` | `DoorState updated: 1` | RX signal value changed |

> **中文注释：** 通过模块名可以快速定位日志来源，`DET` 日志表示有错误发生，`COM` 的 timeout 日志表示接收超时。

---

## 7. Scenario Descriptions / 场景说明

### Scenario 1: Periodic TX Demo

**Duration:** 250 ticks  
**What happens:** App writes VehicleSpeed and EngineSpeed every tick. COM transmits TxPdu_01 at ticks 100 and 200.  
**What to observe:** Two sets of TX log messages at ticks 100 and 200.

```
[TICK 0100][COM] TxPdu_01 periodic TX triggered
[TICK 0200][COM] TxPdu_01 periodic TX triggered
[Scenario 1 COMPLETE] Expected TX at ticks 100 and 200.
```

### Scenario 2: Event TX Demo

**Duration:** 100 ticks  
**What happens:** At tick 50, App writes EventSignal = 0xA5. COM immediately transmits TxPdu_02.  
**What to observe:** TX log messages at tick 50 for TxPdu_02.

```
[TICK 0050][APP] Triggering EventSignal at tick 50
[TICK 0050][COM] TxPdu_02 event TX triggered
[TICK 0050][CANIF] Transmit PDU 1, length=1
```

### Scenario 3: RX Path Demo

**Duration:** 20 ticks  
**What happens:** At tick 10, a simulated CAN frame is injected with DoorState=1, Temperature=30.  
**What to observe:** Signal values read back correctly after injection.

```
[TICK 0010][MAIN] Injecting RxPdu_01 frame at tick 10
[TICK 0010][PDUR] Routing CANIF_RXPDU_01 -> COM_RXPDU_01
[TICK 0010][COM] RxIndication for RxPdu_01, resetting timeout counter
[TICK 0010][APP] DoorState updated: 1
[TICK 0010][APP] Temperature updated: 30
[Scenario 3 COMPLETE] DoorState=1 (expected 1), Temperature=30 (expected 30).
```

### Scenario 4: RX Timeout Demo

**Duration:** 310 ticks  
**What happens:** No RX frame is injected. After 300 ticks, the timeout fires.  
**What to observe:** Timeout log at tick 301.

```
[TICK 0301][COM] RxPdu_01 timeout! No data received for 301 ticks
[TICK 0301][DET] Error: moduleId=0x00B0 ... errorCode=0x05
[Scenario 4 COMPLETE] Expected timeout log at tick 301.
```

### Scenario 5: Error Handling Demo

**Duration:** Instantaneous (no tick loop)  
**What happens:** Invalid IDs and NULL pointers are passed to COM, PduR, and CanIf APIs.  
**What to observe:** Each call returns `ret=1` (E_NOT_OK) and sets `DET isSet=1`.

```
[Test 1] Com_SendSignal(0xFF): ret=1, DET isSet=1, errorCode=0x02
[Test 2] Com_ReceiveSignal(NULL): ret=1, DET isSet=1, errorCode=0x01
[Test 3] PduR_ComTransmit(0xFE): ret=1, DET isSet=1, errorCode=0x02
[Test 4] CanIf_Transmit(0xFE): ret=1, DET isSet=1, errorCode=0x02
[Test 5] CanIf_Transmit(NULL): ret=1, DET isSet=1, errorCode=0x01
```

> **中文注释：** 场景 5 展示了防御性编程：所有无效输入都被检测并上报 DET 错误，不会导致程序崩溃。

---

## 8. Limitations / 限制说明

1. **Single-slot DET buffer**: Only the most recent error is stored. In a real AUTOSAR system, DET may have a larger buffer or forward errors to a diagnostic logger.

2. **No CAN FD support**: PDU size is limited to 8 bytes (CAN 2.0). CAN FD frames (up to 64 bytes) are not supported.

3. **No multi-threading**: The stack is single-threaded and tick-driven. Real ECU software uses RTOS tasks with priorities.

4. **No TP (Transport Protocol)**: Large messages requiring segmentation (ISO 15765-2) are not implemented.

5. **Simulated bus only**: There is no actual CAN hardware interface. The "bus" is an in-memory buffer.

6. **No dynamic configuration**: All PDU counts, signal counts, and routing tables are fixed at compile time.

7. **No signal filtering or invalidation**: COM does not implement signal filtering, deadline monitoring, or signal invalidation as defined in the full AUTOSAR COM specification.

> **中文注释：** 本项目是简化的教学演示，不支持 CAN FD、多线程、传输协议等完整 AUTOSAR 特性。

---

## 9. FAQ / 常见问题

**Q1: Why does the first TX happen at tick 100, not tick 1?**

The TX counter starts at 0 after `Com_Init`. It increments each tick and fires when it reaches the period (100). So the first fire is at tick 100. This matches AUTOSAR COM behavior where the first periodic TX is delayed by one full period.

> **中文注释：** 周期计数器从 0 开始，到达周期值（100）时触发，所以第一次发送在 tick 100。

---

**Q2: What happens if I call `Com_SendSignal` for an RX signal?**

The function will succeed (return `E_OK`) but has no effect on TX buffers. RX signals are read-only from the application's perspective — their values come from received PDU data, not from `Com_SendSignal`.

---

**Q3: Why does the timeout fire at tick 301, not tick 300?**

The timeout condition is `counter > threshold` (strictly greater than). At tick 300, the counter equals the threshold (300 == 300), which is not yet exceeded. At tick 301, the counter is 301 > 300, so the timeout fires.

> **中文注释：** 超时条件是严格大于阈值（`> 300`），所以在 tick 301 触发，而不是 tick 300。

---

**Q4: Can I add a new signal?**

Yes. You need to:
1. Add a new signal ID constant in `config/Com_Cfg.h`
2. Increment `COM_NUM_SIGNALS`
3. Add a new entry to the signal descriptor table in `src/Demo_Config.c`
4. If it's a new PDU, also update `COM_NUM_TX_PDUS` or `COM_NUM_RX_PDUS` and add PDU descriptors
5. Rebuild with `make clean && make`

---

**Q5: Why does PduR exist if COM and CanIf use the same PDU IDs (0, 1)?**

In this demo, the IDs happen to match for simplicity. In real AUTOSAR systems, COM and CanIf have independent ID spaces managed by different tools. PduR provides the indirection that allows them to evolve independently. The routing table is the single place where the mapping is defined.

> **中文注释：** 本演示中 COM 和 CanIf 的 PDU ID 恰好相同，但实际 AUTOSAR 系统中两者 ID 空间独立，PduR 提供解耦。

---

**Q6: What does `DET_E_TIMEOUT` (0x05) mean in the log?**

It means the RX timeout threshold was exceeded for RxPdu_01. No CAN frame was received for more than 300 consecutive ticks. In a real vehicle, this might indicate a sensor failure or a broken CAN bus connection.

---

**Q7: How do I verify the signal byte packing is correct?**

Run Scenario 3 and check the injected data matches the read-back values:
```bash
./ComPduRCanIf_Demo 3
# Look for: DoorState=1 (expected 1), Temperature=30 (expected 30)
```

For TX packing, run the test suite which verifies the full TX path:
```bash
make test
# Look for: [PASS] Full TX path: no DET errors
```

---

**Q8: Is this code production-ready?**

No. This is a simplified educational demo. Production AUTOSAR COM/PduR/CanIf implementations are generated by tools (e.g., Vector DaVinci, EB tresos) from ARXML configuration files and include many additional features: signal filtering, deadline monitoring, signal groups, TP routing, and more.

> **中文注释：** 本代码仅用于教学，不适合生产环境。实际 AUTOSAR 代码由工具从 ARXML 配置文件生成。
