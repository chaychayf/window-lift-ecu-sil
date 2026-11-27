# Makefile principal du projet
#   make build  : compile l'ECU
#   make test   : lance les tests unitaires
#   make coverage : tests unitaires + rapport de couverture (lignes, branches)
#   make mcdc   : couverture MC/DC (gcc 14)
#   make clean  : supprime tous les fichiers générés

.PHONY: all build test coverage mcdc clean

all: build test

build:
	$(MAKE) -C ecu

test:
	$(MAKE) -C tests/unit test

clean:
	$(MAKE) -C ecu clean
	$(MAKE) -C tests/unit clean

coverage:
	$(MAKE) -C tests/unit coverage

mcdc:
	$(MAKE) -C tests/unit mcdc
