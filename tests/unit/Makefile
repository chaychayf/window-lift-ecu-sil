# Tests unitaires (Unity)
#   make        : compile et lance les tests
#   make clean  : supprime les fichiers générés

CC      ?= gcc
CFLAGS  := -std=c99 -Wall -Wextra -Werror -g -O0
SRC_DIR := ../../ecu/src
INC     := -I$(SRC_DIR) -Iunity
BUILD   := build
RUNNER  := $(BUILD)/test_window_ctrl

SRCS := test_window_ctrl.c $(SRC_DIR)/window_ctrl.c unity/unity.c

.PHONY: all test clean

all: test

test: $(RUNNER)
	./$(RUNNER)

$(RUNNER): $(SRCS) $(SRC_DIR)/window_ctrl.h | $(BUILD)
	$(CC) $(CFLAGS) $(INC) $(SRCS) -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
