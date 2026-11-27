# Tests unitaires (Unity)
#   make           : compile et lance les tests
#   make coverage  : lance les tests avec mesure de couverture (gcov/lcov)
#                    rapport HTML : build/coverage/index.html
#   make mcdc      : couverture MC/DC (nécessite gcc 14 ou plus récent)
#   make clean     : supprime les fichiers générés

CC      ?= gcc
CFLAGS  := -std=c99 -Wall -Wextra -Werror -g -O0
SRC_DIR := ../../ecu/src
INC     := -I$(SRC_DIR) -Iunity
BUILD   := build
RUNNER  := $(BUILD)/test_window_ctrl

SRCS := test_window_ctrl.c $(SRC_DIR)/window_ctrl.c unity/unity.c

# --- Couverture ------------------------------------------------------------
COV_DIR    := $(BUILD)/cov
COV_RUNNER := $(COV_DIR)/test_window_ctrl
COV_INFO   := $(COV_DIR)/coverage.info
COV_HTML   := $(BUILD)/coverage
LCOV_OPTS  := --rc branch_coverage=1 --quiet

.PHONY: all test coverage mcdc clean

all: test

test: $(RUNNER)
	./$(RUNNER)

$(RUNNER): $(SRCS) $(SRC_DIR)/window_ctrl.h | $(BUILD)
	$(CC) $(CFLAGS) $(INC) $(SRCS) -o $@

# On compile window_ctrl.c avec --coverage : gcc ajoute des compteurs qui
# enregistrent chaque ligne et chaque branche exécutée (fichiers .gcda).
coverage: | $(BUILD)
	rm -rf $(COV_DIR) $(COV_HTML)
	mkdir -p $(COV_DIR)
	$(CC) $(CFLAGS) --coverage $(INC) -c $(SRC_DIR)/window_ctrl.c -o $(COV_DIR)/window_ctrl.o
	$(CC) $(CFLAGS) $(INC) -c test_window_ctrl.c -o $(COV_DIR)/test_window_ctrl.o
	$(CC) $(CFLAGS) $(INC) -c unity/unity.c -o $(COV_DIR)/unity.o
	$(CC) --coverage $(COV_DIR)/*.o -o $(COV_RUNNER)
	./$(COV_RUNNER)
	lcov $(LCOV_OPTS) --capture --directory $(COV_DIR) --output-file $(COV_INFO)
	lcov $(LCOV_OPTS) --extract $(COV_INFO) '*/ecu/src/*' --output-file $(COV_INFO)
	genhtml $(LCOV_OPTS) $(COV_INFO) --output-directory $(COV_HTML) --title "window_ctrl - tests unitaires"
	@echo ""
	@echo "=== Couverture de ecu/src ==="
	@lcov --rc branch_coverage=1 --summary $(COV_INFO) 2>&1 | grep -E "lines|functions|branches"
	@echo "Rapport HTML : tests/unit/$(COV_HTML)/index.html"

# --- Couverture MC/DC -------------------------------------------------------
# MC/DC (Modified Condition / Decision Coverage) : chaque condition d'un if
# doit avoir été vue VRAIE et FAUSSE, et avoir changé seule le résultat.
# Exigée par l'ISO 26262 pour les logiciels ASIL D. Option gcc 14 :
# -fcondition-coverage, lue ensuite par gcov --conditions.
CC_MCDC   ?= gcc-14
GCOV_MCDC ?= gcov-14
MCDC_DIR  := $(BUILD)/mcdc

mcdc: | $(BUILD)
	rm -rf $(MCDC_DIR)
	mkdir -p $(MCDC_DIR)
	$(CC_MCDC) $(CFLAGS) --coverage -fcondition-coverage $(INC) -c $(abspath $(SRC_DIR))/window_ctrl.c -o $(MCDC_DIR)/window_ctrl.o
	$(CC_MCDC) $(CFLAGS) $(INC) test_window_ctrl.c unity/unity.c $(MCDC_DIR)/window_ctrl.o --coverage -o $(MCDC_DIR)/test_window_ctrl
	./$(MCDC_DIR)/test_window_ctrl
	@echo ""
	@echo "=== Couverture MC/DC de window_ctrl.c ==="
	@cd $(MCDC_DIR) && $(GCOV_MCDC) --conditions --branch-probabilities -o . $(abspath $(SRC_DIR))/window_ctrl.c | grep -E "Lines|Branches|Condition" | head -3
	@echo "Détail ligne par ligne : tests/unit/$(MCDC_DIR)/window_ctrl.c.gcov"

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
