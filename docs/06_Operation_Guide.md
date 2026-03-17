# 06 Operation Guide
# ComPduRCanIf_CommunicationStackDemo — 操作指南

## 1. Environment Requirements / 环境要求

### Minimum Requirements / 最低要求

| Component | Minimum Version | Notes |
|-----------|----------------|-------|
| GCC | 7.0+ | C11 support required (`-std=c11`) |
| GNU Make | 3.81+ | For `make`-based build |
| CMake | 3.10+ | For CMake-based build (optional) |
| OS | Any | Linux, Windows (MinGW), macOS |

### Recommended Setup / 推荐配置

- **Linux/macOS:** GCC 9+ or Clang 10+, GNU Make 4.x
- **Windows:** MinGW-w64 (GCC 9+) via MSYS2, or WSL2 with Ubuntu

> **中文注释：** 最低要求 GCC 7+，支持 C11 标准。Windows 用户推荐使用 MSYS2 安装 MinGW-w64。

### Verify Your Environment / 验证环境

```bash
# Check GCC version
gcc --version
# Expected: gcc (GCC) 9.x.x or higher

# Check Make version
make --version
# Expected: GNU Make 4.x

# Check CMake version (optional)
cmake --version
# Expected: cmake version 3.10 or higher
```

---

## 2. Compile Steps — Linux / macOS / 编译步骤（Linux/macOS）

### Using GNU Make (recommended) / 使用 GNU Make（推荐）

```bash
# Navigate to the project directory
cd ComPduRCanIf_CommunicationStackDemo

# Build the demo executable
make

# Expected output:
# gcc -std=c11 -Wall -Wextra -Iinc -Iconfig -o ComPduRCanIf_Demo \
#     src/Demo_Log.c src/Det.c src/CanIf.c src/PduR.c src/Com.c \
#     src/App.c src/Demo_Config.c src/main.c
# Built: ComPduRCanIf_Demo

# Build the test executable
make test

# Clean all build artifacts
make clean
```

### Using CMake / 使用 CMake

```bash
cd ComPduRCanIf_CommunicationStackDemo

# Configure (creates build/ directory)
cmake -B build

# Build both demo and test executables
cmake --build build

# Run tests via CTest
ctest --test-dir build --output-on-failure

# Run demo directly
./build/ComPduRCanIf_Demo
```

> **中文注释：** CMake 构建会在 `build/` 目录生成可执行文件，`ctest` 自动运行测试套件。

---

## 3. Compile Steps — Windows / 编译步骤（Windows）

### Using MinGW-w64 (MSYS2) / 使用 MinGW-w64

```bat
REM Open MSYS2 MinGW 64-bit terminal, then:
cd /c/path/to/ComPduRCanIf_CommunicationStackDemo

REM Build demo
make

REM Build and run tests
make test
```

### Using CMake on Windows / Windows 下使用 CMake

```bat
cd ComPduRCanIf_CommunicationStackDemo

REM Configure with MinGW Makefiles generator
cmake -B build -G "MinGW Makefiles"

REM Build
cmake --build build

REM Run tests
ctest --test-dir build --output-on-failure
```

### Using WSL2 / 使用 WSL2

```bash
# In WSL2 terminal (Ubuntu)
cd /mnt/c/path/to/ComPduRCanIf_CommunicationStackDemo
make demo
```

> **中文注释：** Windows 用户也可以使用 WSL2（Windows Subsystem for Linux）运行 Linux 命令。

---

## 4. Run Steps / 运行步骤

### Run All 5 Scenarios / 运行全部 5 个场景

```bash
# Linux/macOS
./ComPduRCanIf_Demo

# Windows
ComPduRCanIf_Demo.exe
```

### Run a Specific Scenario / 运行指定场景

```bash
# Scenario 1: Periodic TX
./ComPduRCanIf_Demo 1

# Scenario 2: Event TX
./ComPduRCanIf_Demo 2

# Scenario 3: RX Path
./ComPduRCanIf_Demo 3

# Scenario 4: RX Timeout
./ComPduRCanIf_Demo 4

# Scenario 5: Error Handling
./ComPduRCanIf_Demo 5
```

### Using the Helper Scripts / 使用辅助脚本

```bash
# Linux/macOS
chmod +x scripts/run_demo.sh
./scripts/run_demo.sh

# Windows
scripts\run_demo.bat
```

> **中文注释：** 可执行文件接受 1–5 的参数选择场景，不带参数则运行全部 5 个场景。

---

## 5. How to Select a Scenario / 如何选择场景

| Argument | Scenario | What It Demonstrates |
|----------|----------|----------------------|
| `1` | Periodic TX | TxPdu_01 fires at tick 100 and 200 |
| `2` | Event TX | TxPdu_02 fires at tick 50 when EventSignal is written |
| `3` | RX Path | Inject RxPdu_01 at tick 10, read DoorState=1, Temperature=30 |
| `4` | RX Timeout | No RX for 310 ticks triggers timeout log at tick 301 |
| `5` | Error Handling | Invalid IDs and NULL pointers trigger DET errors |
| (none) | All | Runs scenarios 1–5 in sequence |

---

## 6. How to Read Logs / 如何读取日志

All log output follows this format:

```
[TICK XXXX][MODULE] message
```

| Field | Description |
|-------|-------------|
| `TICK XXXX` | Zero-padded 4-digit tick counter |
| `MODULE` | Source module: `APP`, `COM`, `PDUR`, `CANIF`, `DET`, `MAIN` |
| `message` | Human-readable event description |

### Example Log Output (Scenario 1) / 示例日志（场景 1）

```
[TICK 0100][COM] TxPdu_01 periodic TX triggered
[TICK 0100][PDUR] Routing COM_TXPDU_01 -> CANIF_TXPDU_01
[TICK 0100][CANIF] Transmit PDU 0, length=4
[TICK 0100][CANIF] TxConfirmation PDU 0: E_OK
[TICK 0100][COM] TxConfirmation for TxPdu_01: E_OK
[TICK 0200][COM] TxPdu_01 periodic TX triggered
...
```

### Example Log Output (Scenario 4 — Timeout) / 示例日志（场景 4 — 超时）

```
[TICK 0301][COM] RxPdu_01 timeout! No data received for 301 ticks
[TICK 0301][DET] Error: moduleId=0x00B0 instanceId=0 apiId=X errorCode=0x05
```

### Example Log Output (Scenario 5 — DET Error) / 示例日志（场景 5 — DET 错误）

```
[TICK 0000][DET] Error: moduleId=0x00B0 instanceId=0 apiId=1 errorCode=0x02
[Test 1] Com_SendSignal(0xFF): ret=1, DET isSet=1, errorCode=0x02
```

> **中文注释：** 日志按 tick 顺序输出，可通过模块名快速定位问题层。DET 错误码 0x02 表示无效 PDU ID。

---

## 7. How to Modify Configuration Parameters / 如何修改配置参数

All configuration is in the `config/` directory. Modify these files and rebuild.

### Change TX Period / 修改发送周期

```c
// config/Com_Cfg.h
#define COM_TXPDU_01_PERIOD  (100u)  // Change to 50 for 50-tick period
```

### Change RX Timeout Threshold / 修改接收超时阈值

```c
// config/Com_Cfg.h
#define COM_RXPDU_TIMEOUT_THRESHOLD  (300u)  // Change to 500 for longer timeout
```

### Change Maximum Tick Count / 修改最大 tick 数

```c
// config/Demo_Cfg.h
#define DEMO_MAX_TICKS  (400u)  // Change to run longer scenarios
```

### Change PDU Payload Size / 修改 PDU 载荷大小

```c
// config/Demo_Cfg.h
#define CANIF_PDU_MAX_LENGTH  (8u)  // CAN frame max is 8 bytes (CAN 2.0)

// config/Com_Cfg.h
#define COM_PDU_MAX_LENGTH  (8u)
```

After modifying any config file, rebuild:

```bash
make clean && make
```

> **中文注释：** 修改配置文件后必须重新编译（`make clean && make`），所有配置均为编译期常量。

---

## 8. How to Run Tests / 如何运行测试

### Run All Tests / 运行全部测试

```bash
# Build and run test suite
make test

# Expected output:
# === ComPduRCanIf Test Suite ===
# --- TX Path Tests ---
#   [PASS] Com_SendSignal(VEHICLE_SPEED) returns E_OK
#   [PASS] Com_SendSignal(EVENT_SIGNAL) returns E_OK
#   ...
# --- RX Path Tests ---
#   [PASS] RX path: DoorState == 1 after injection
#   ...
# === TOTAL: 25 passed, 0 failed ===
```

### Run Tests with CMake / 使用 CMake 运行测试

```bash
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure -V
```

### Run Tests on Windows / Windows 下运行测试

```bat
make test
REM or
ComPduRCanIf_Tests.exe
```

### Test Output Interpretation / 测试输出解读

- `[PASS]` — test case passed
- `[FAIL]` — test case failed (followed by the assertion that failed)
- Final line shows total pass/fail count

> **中文注释：** 测试套件使用简单的断言宏，无需外部测试框架，`[PASS]` 表示通过，`[FAIL]` 表示失败。

---

## 9. Common Errors and Troubleshooting / 常见错误与排查

### Error: `gcc: command not found`

**Cause:** GCC is not installed or not in PATH.

**Fix (Linux):**
```bash
sudo apt-get install gcc   # Ubuntu/Debian
sudo yum install gcc       # CentOS/RHEL
```

**Fix (Windows):** Install MSYS2 from https://www.msys2.org/ and run:
```bash
pacman -S mingw-w64-x86_64-gcc
```

---

### Error: `fatal error: Platform_Types.h: No such file or directory`

**Cause:** Running `gcc` from the wrong directory, or missing `-I` flags.

**Fix:** Always run `make` from the `ComPduRCanIf_CommunicationStackDemo/` directory, not from a subdirectory.

```bash
# Wrong:
cd src && gcc main.c

# Correct:
cd ComPduRCanIf_CommunicationStackDemo && make
```

> **中文注释：** 必须在项目根目录（`ComPduRCanIf_CommunicationStackDemo/`）下运行 `make`，否则头文件路径不正确。

---

### Error: `undefined reference to 'PduR_Config'`

**Cause:** `Demo_Config.c` is not included in the compilation.

**Fix:** Use `make` instead of compiling individual files manually. The Makefile includes all required source files.

---

### Warning: `implicit declaration of function`

**Cause:** A header file is missing from an include path.

**Fix:** Ensure you are using `make` with the correct `CFLAGS = -Iinc -Iconfig`.

---

### Test Failure: `Timeout: fires exactly once over 350 ticks` FAIL

**Cause:** The `RxTimeoutActive` flag may not be implemented correctly.

**Investigation:**
```bash
# Run scenario 4 to see timeout log output
./ComPduRCanIf_Demo 4 | grep -i timeout
```

---

### No Output / Silent Failure

**Cause:** stdout may be buffered. `Demo_Log` calls `fflush(stdout)` after each message, but if the program crashes before output, nothing appears.

**Fix:** Run with a debugger:
```bash
gcc -g -std=c11 -Wall -Wextra -Iinc -Iconfig -o demo_debug \
    src/Demo_Log.c src/Det.c src/CanIf.c src/PduR.c src/Com.c \
    src/App.c src/Demo_Config.c src/main.c
gdb ./demo_debug
```

> **中文注释：** 如果程序无输出，可能是崩溃导致，使用 `-g` 编译后用 gdb 调试。
