# 项目名称：ComPduRCanIf_CommunicationStackDemo

---

## 1. What

这个项目用纯 C 语言实现了一套简化版 AUTOSAR 通信栈中间件，完整模拟了车载 ECU 软件中 Application → COM → PduR → CanIf 四层之间的通信链路。

**项目目标：** 在普通 PC 上（无需真实 ECU 硬件或 AUTOSAR 工具链）运行一个可演示、可测试、结构清晰的通信栈 Demo，用于学习、面试展示和 GitHub 开源。

**最终交付物：**
- 完整可编译运行的 C 工程（GCC，零外部依赖）
- 5 个可独立运行的演示场景
- 33 个自动化单元测试（全部通过）
- 9 份技术文档 + README

**核心功能：**
- **发送链路**：App 写信号 → COM 打包成 PDU → PduR 路由 → CanIf 模拟发送 → TxConfirmation 回调
- **接收链路**：CanIf 注入帧 → PduR 路由 → COM 解包 → App 读信号
- **周期发送**：TxPdu_01（VehicleSpeed + EngineSpeed）每 100 个 tick 自动发送一次
- **事件发送**：TxPdu_02（EventSignal）写入后立即触发发送
- **接收超时检测**：RxPdu_01 超过 300 个 tick 未收到数据，触发 DET 错误并记录日志
- **错误防护**：非法 PDU ID、NULL 指针、未初始化调用均通过 DET 模块捕获并返回错误码

---

## 2. Why

**背景问题：** AUTOSAR 通信栈是车载软件工程师的核心知识点，但真实的 AUTOSAR 工程依赖昂贵的商业工具链（如 Vector DaVinci、EB tresos），普通开发者无法直接上手实验。

**这个项目解决的问题：**
1. 让开发者在没有 ECU 硬件和 AUTOSAR 工具的情况下，直观理解 COM/PduR/CanIf 三层的职责划分和协作方式
2. 提供一个可以单步调试、日志可观测的通信栈实现，帮助理解信号打包、PDU 路由、TxConfirmation 回调等核心机制
3. 作为面试项目，能在 15 分钟内完整讲清楚 AUTOSAR 通信栈的工程思想，比单纯背概念更有说服力

**实际价值：**
- 对学习者：有完整代码和文档，可以直接 clone 运行，逐层理解通信栈
- 对求职者：代码量适中（约 1500 行 C），结构清晰，适合在面试中作为实战项目讲解
- 对团队：可作为新人培训的参考实现，演示 AUTOSAR 分层设计的工程规范

---

## 3. How

**技术栈：**
- 语言：C11（`gcc -std=c11`，零外部依赖）
- 构建：GNU Make + CMake 双支持
- 平台：Linux / Windows（MinGW）/ macOS

**模块划分：**

| 模块 | 文件 | 职责 |
|------|------|------|
| App | `src/App.c` | 模拟应用层，周期更新信号值，读取接收信号 |
| COM | `src/Com.c` | 信号打包/解包，周期/事件发送调度，接收超时计数 |
| PduR | `src/PduR.c` | 编译期静态路由表，COM PDU ID ↔ CanIf PDU ID 映射 |
| CanIf | `src/CanIf.c` | TX 缓冲区模拟发送，MainFunction 触发 TxConfirmation，RxIndication 上报接收 |
| DET | `src/Det.c` | 单槽错误记录器，所有层的非法调用统一上报 |
| Demo_Log | `src/Demo_Log.c` | `[TICK XXXX][MODULE]` 格式的 tick 时间戳日志 |
| Demo_Config | `src/Demo_Config.c` | 所有信号描述符、PDU 配置、路由表的静态定义 |

**整体开发步骤（自底向上）：**
1. 定义基础类型头文件（`Platform_Types.h`、`Std_Types.h`、`Demo_Types.h`）
2. 定义编译期配置（`Com_Cfg.h`、`PduR_Cfg.h`、`CanIf_Cfg.h`）
3. 实现 DET 和 Demo_Log 工具模块
4. 实现 CanIf → PduR → COM → App（自底向上，每层依赖下层接口）
5. 实现 `Demo_Config.c` 静态配置表（信号描述符、路由表）
6. 实现 `main.c` 五个演示场景
7. 编写单元测试（`test/` 目录，5 个测试文件，33 个测试用例）
8. 编写 Makefile / CMakeLists.txt，验证零警告编译

**测试与交付：**
- `mingw32-make test` / `make test`：编译并运行全部 33 个测试，输出 `ALL TESTS PASSED`
- `mingw32-make demo` / `make demo`：运行全部 5 个演示场景，日志输出可视化验证
- 单场景运行：`./ComPduRCanIf_Demo 3`（只跑场景 3）

---

## 4. 项目难点

**难点一：分层解耦与回调方向的正确实现**

AUTOSAR 的依赖方向是单向向下的（App → COM → PduR → CanIf），但 TxConfirmation 和 RxIndication 是从下层回调上层。如果头文件包含关系处理不当，会产生循环依赖。解决方式是：CanIf 的 `MainFunction` 直接调用 `PduR_CanIfTxConfirmation`，PduR 再调用 `Com_TxConfirmation`，每层只包含相邻层的头文件，严格保持单向依赖。

**难点二：静态配置表与运行时状态的分离**

信号描述符（PDU ID、字节偏移、长度、方向）、路由表、PDU 配置全部是编译期常量，存放在 `Demo_Config.c` 中，通过指针传入各模块的 `_Init` 函数。运行时状态（TX 缓冲区、超时计数器、pending 标志）是各模块内部的静态数组。两者必须严格分离，否则无法做到"同一套实现、不同配置可复用"的 AUTOSAR 设计目标。

**难点三：接收超时的精确触发时机**

超时阈值是 300 tick，但超时必须在第 301 次调用 `Com_MainFunctionRx` 时触发（即计数器从 300 变为 301 的那一刻），而不是在第 300 次。同时，`Com_RxIndication` 必须将计数器重置为 0，使得超时可以在收到新数据后重新计时。测试用例专门验证了"第 300 tick 不触发、第 301 tick 触发、收到数据后重置"三个边界条件。

**难点四：信号打包的字节对齐与多信号共享 PDU**

TxPdu_01 同时承载 VehicleSpeed（uint16，偏移 0-1）和 EngineSpeed（uint16，偏移 2-3），两个信号共享同一个 8 字节 PDU 缓冲区。`Com_SendSignal` 必须按信号描述符中的 `byteOffset` 和 `byteLength` 精确写入，不能覆盖其他信号的字节。测试通过"写入一个信号后验证另一个信号字节不变"来保证正确性。

**难点五：测试隔离——每个测试用例必须重新初始化全栈**

所有模块都有静态内部状态（init 标志、缓冲区、计数器）。如果测试用例之间不做完整的 `_Init` 重置，前一个测试的残留状态会污染后续测试结果。解决方式是每个测试函数开头都调用完整的 `Stack_Init()`（Det_Init → CanIf_Init → PduR_Init → Com_Init → App_Init），确保每个测试从干净状态开始。
