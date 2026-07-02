CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g
CPPFLAGS ?= -Iinclude
LDFLAGS ?=
PTHREAD ?= -pthread

BIN_DIR := bin
LOG_DIR := logs
DATA_DIR := data

TASK1 := $(BIN_DIR)/task1_process_threading
TASK2 := $(BIN_DIR)/task2_memory_simulator
TASK3 := $(BIN_DIR)/task3_secure_file_manager
TASK4_SERVER := $(BIN_DIR)/task4_server
TASK4_CLIENT := $(BIN_DIR)/task4_client
TEST_RUNNER := $(BIN_DIR)/test_runner

.PHONY: all clean demo test dirs

all: dirs $(TASK1) $(TASK2) $(TASK3) $(TASK4_SERVER) $(TASK4_CLIENT) $(TEST_RUNNER)

dirs:
	mkdir -p $(BIN_DIR) $(LOG_DIR) $(DATA_DIR)

$(TASK1): src/task1/process_threading.c src/common/logging.c include/common/logging.h
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(PTHREAD) $(LDFLAGS)

$(TASK2): src/task2/memory_simulator.c src/common/logging.c include/common/logging.h
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(LDFLAGS)

$(TASK3): src/task3/secure_file_manager.c src/common/logging.c include/common/logging.h include/common/crypto_demo.h src/common/crypto_demo.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(LDFLAGS)

$(TASK4_SERVER): src/task4/server.c src/task4/protocol.c src/common/logging.c include/task4/protocol.h include/common/logging.h
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(PTHREAD) $(LDFLAGS)

$(TASK4_CLIENT): src/task4/client.c src/task4/protocol.c src/common/logging.c include/task4/protocol.h include/common/logging.h
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(LDFLAGS)

$(TEST_RUNNER): tests/test_runner.c src/task2/memory_simulator.c src/common/logging.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -DUNIT_TEST $^ -o $@ $(LDFLAGS)

demo: all
	./$(TASK1) > $(LOG_DIR)/task1_process_threading.log
	./$(TASK2) COMPARE > $(LOG_DIR)/task2_memory_comparison.log
	./$(TASK3) demo > $(LOG_DIR)/task3_secure_file_manager.log
	@echo "Task 4 demo requires two terminals:"
	@echo "  ./$(TASK4_SERVER) 5050"
	@echo "  ./$(TASK4_CLIENT) 127.0.0.1 5050 demo > $(LOG_DIR)/task4_network_demo.log"

test: all
	./$(TEST_RUNNER)

clean:
	rm -rf $(BIN_DIR) build
