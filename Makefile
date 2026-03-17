# =============================================================================
# Makefile — ComPduRCanIf_CommunicationStackDemo
# =============================================================================
# Targets:
#   all    — build the demo executable (default)
#   demo   — build and run the demo (all 5 scenarios)
#   test   — build and run the test suite
#   clean  — remove all build artifacts
#
# Usage:
#   make          # build demo
#   make demo     # build and run demo
#   make test     # build and run tests
#   make clean    # clean up
# =============================================================================

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Iinc -Iconfig
LDFLAGS =

# Source files for the demo executable (excludes test files)
DEMO_SRCS = src/Demo_Log.c \
            src/Det.c \
            src/CanIf.c \
            src/PduR.c \
            src/Com.c \
            src/App.c \
            src/Demo_Config.c \
            src/main.c

# Source files for the test executable (excludes main.c, includes test files)
TEST_SRCS = src/Demo_Log.c \
            src/Det.c \
            src/CanIf.c \
            src/PduR.c \
            src/Com.c \
            src/App.c \
            src/Demo_Config.c \
            test/test_main.c \
            test/test_tx_path.c \
            test/test_rx_path.c \
            test/test_timeout.c \
            test/test_invalid_id.c \
            test/test_periodic_tx.c

DEMO_EXE  = ComPduRCanIf_Demo
TEST_EXE  = ComPduRCanIf_Tests

.PHONY: all demo test clean

all: $(DEMO_EXE)

$(DEMO_EXE): $(DEMO_SRCS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^
	@echo "Built: $(DEMO_EXE)"

demo: $(DEMO_EXE)
	./$(DEMO_EXE)

$(TEST_EXE): $(TEST_SRCS)
	$(CC) $(CFLAGS) $(LDFLAGS) -Itest -o $@ $^
	@echo "Built: $(TEST_EXE)"

test: $(TEST_EXE)
	./$(TEST_EXE)

clean:
	rm -f $(DEMO_EXE) $(TEST_EXE) *.o
	@echo "Cleaned."
