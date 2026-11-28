# Makefile principal du projet
#   make build  : compile l'ECU
#   make test   : lance les tests unitaires
#   make coverage : tests unitaires + rapport de couverture (lignes, branches)
#   make mcdc   : couverture MC/DC (gcc 14)
#   make misra  : analyse statique MISRA C:2012 (cppcheck)
#   make clean  : supprime tous les fichiers générés

.PHONY: all build test coverage mcdc misra clean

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

# --- Analyse statique MISRA C:2012 ------------------------------------------
# Échoue (code retour 1) au moindre écart non justifié.
# unusedFunction est désactivé tant que main.c n'existe pas (étape 8) :
# les fonctions publiques ne sont appelées que par les tests, non analysés ici.
CPPCHECK_OPTS := --addon=misra --std=c99 --enable=style,warning,performance,portability \
                 --inline-suppr --suppress=missingIncludeSystem --suppress=unusedFunction \
                 --error-exitcode=1 --quiet -I ecu/src

misra:
	cppcheck $(CPPCHECK_OPTS) ecu/src/
	@echo "Analyse MISRA OK : aucun écart non justifié."
