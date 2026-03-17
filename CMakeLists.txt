cmake_minimum_required(VERSION 3.10)
project(ComPduRCanIf_CommunicationStackDemo C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Common include directories
include_directories(inc config)

# Common source files (shared by demo and test targets)
set(STACK_SRCS
    src/Demo_Log.c
    src/Det.c
    src/CanIf.c
    src/PduR.c
    src/Com.c
    src/App.c
    src/Demo_Config.c
)

# Compiler warnings
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# -----------------------------------------------------------------------
# Demo executable
# -----------------------------------------------------------------------
add_executable(ComPduRCanIf_Demo
    ${STACK_SRCS}
    src/main.c
)

# -----------------------------------------------------------------------
# Test executable
# -----------------------------------------------------------------------
add_executable(ComPduRCanIf_Tests
    ${STACK_SRCS}
    test/test_main.c
    test/test_tx_path.c
    test/test_rx_path.c
    test/test_timeout.c
    test/test_invalid_id.c
    test/test_periodic_tx.c
)
target_include_directories(ComPduRCanIf_Tests PRIVATE test)

# -----------------------------------------------------------------------
# CTest integration
# -----------------------------------------------------------------------
enable_testing()
add_test(NAME CommunicationStackTests COMMAND ComPduRCanIf_Tests)
