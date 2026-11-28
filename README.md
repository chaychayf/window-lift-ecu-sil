# Window Lift ECU – Banc de validation SIL

Banc de test **Software-in-the-Loop (SIL)** pour un calculateur automobile simulé :
un contrôleur de **lève-vitre électrique** écrit en C, testé automatiquement sur PC
via un **bus CAN virtuel**, sans aucun matériel.

> 🚧 Projet en cours de construction – étape 6 / 14 : 40 tests unitaires, couverture 100 % lignes / branches / MC/DC ([détails](docs/coverage.md)), 0 écart MISRA ([détails](docs/misra_deviations.md)).

## Objectifs

- Spécifier le comportement de l'ECU sous forme d'**exigences testables** (REQ-001 à REQ-012)
- Vérifier la logique par des **tests unitaires** en C (Unity) avec mesure de **couverture**
- Contrôler la conformité **MISRA C** par analyse statique (cppcheck)
- Valider l'ECU complet par des **tests système** en Python sur bus CAN (python-can, cantools, pytest)
- Implémenter et tester des **diagnostics UDS** (ISO 14229)
- Vérifier la robustesse par **injection de défauts**
- Produire une **matrice de traçabilité** exigences → tests → résultats
- Tout rejouer automatiquement en **intégration continue** (GitHub Actions)

## Structure du dépôt

```
window-lift-ecu-sil/
├── ecu/src/                  # Code C de l'ECU (logique, CAN, UDS)
├── dbc/                      # Base de messages CAN (fichier DBC)
├── requirements/             # Exigences du lève-vitre
├── tests/
│   ├── unit/                 # Tests unitaires C (Unity)
│   ├── integration/          # Tests système Python sur vcan0
│   └── fault_injection/      # Tests de robustesse
├── tools/                    # Scripts (matrice de traçabilité, rapports)
├── docs/                     # Plan de test, écarts MISRA
└── .github/workflows/        # Intégration continue
```

## Outils

C (gcc, make) · Unity · gcov/lcov · cppcheck (MISRA) · Linux SocketCAN (vcan) ·
Python · python-can · cantools · pytest · udsoncan · GitHub Actions

## Normes et références

Cycle en V · ISO 26262 (sécurité fonctionnelle) · ASPICE (SWE.4 à SWE.6) · MISRA C:2012 · ISO 14229 (UDS)

## Lancer les tests

Prérequis : `gcc` et `make` (Linux ou WSL).

```bash
make test     # compile et lance les tests unitaires
make coverage # tests + couverture lignes/branches (nécessite lcov)
make mcdc     # tests + couverture MC/DC (nécessite gcc-14)
make misra    # analyse statique MISRA C:2012 (nécessite cppcheck)
make build    # compile l'ECU seul
make clean    # supprime les fichiers générés
```
