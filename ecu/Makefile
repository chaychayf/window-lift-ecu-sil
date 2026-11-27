# Makefile de l'ECU
#   make        : compile la logique (vérification sans avertissement)
#   make clean  : supprime les fichiers générés

CC      ?= gcc
CFLAGS  := -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -O2
SRC_DIR := src
BUILD   := build

OBJS := $(BUILD)/window_ctrl.o

.PHONY: all clean

all: $(OBJS)
	@echo "Compilation OK, aucun avertissement."

$(BUILD)/%.o: $(SRC_DIR)/%.c $(SRC_DIR)/%.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
