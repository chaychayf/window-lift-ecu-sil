# Makefile principal du projet
#   make build  : compile l'ECU
#   make test   : lance les tests unitaires
#   make clean  : supprime tous les fichiers générés

.PHONY: all build test clean

all: build test

build:
	$(MAKE) -C ecu

test:
	$(MAKE) -C tests/unit test

clean:
	$(MAKE) -C ecu clean
	$(MAKE) -C tests/unit clean
