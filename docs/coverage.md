# Couverture de code – `window_ctrl.c`

Mesurée sur les 40 tests unitaires de `tests/unit/test_window_ctrl.c`.

| Critère | Résultat | Commande |
|---|---|---|
| Lignes (statement coverage) | **100 %** (118 / 118) | `make coverage` |
| Fonctions | **100 %** (9 / 9) | `make coverage` |
| Branches (decision coverage) | **100 %** (95 / 95) | `make coverage` |
| Conditions MC/DC | **100 %** (82 / 82 résultats de conditions) | `make mcdc` (gcc 14) |

Le rapport HTML détaillé est généré dans `tests/unit/build/coverage/index.html`
(non versionné : il est régénéré à chaque mesure).

## Les trois niveaux de couverture

Exemple avec la condition de l'anti-pincement :

```c
if (is_moving_up(ctx->state) && (current_ma > WINDOW_CTRL_PINCH_MA))
```

| Niveau | Ce qu'il exige | Pour cet exemple |
|---|---|---|
| **Lignes** | Chaque ligne exécutée au moins une fois | Passer une fois sur le `if` |
| **Branches** | Chaque décision vue vraie ET fausse | Un cas où l'on recule, un cas où l'on ne recule pas |
| **MC/DC** | Chaque condition vue vraie et fausse, et montrer qu'elle change **à elle seule** le résultat | (montée, 2100 mA) → recul · (montée, 1900 mA) → pas de recul · (descente, 2100 mA) → pas de recul |

L'ISO 26262-6 (tableau 12) recommande la couverture des instructions pour
l'ASIL A, des branches pour l'ASIL B et C, et **MC/DC pour l'ASIL D**
(le niveau le plus critique).

## Vérification que la mesure est fiable

En désactivant le test `test_ROB_compteurs_satures_sur_tres_longue_duree`,
la couverture des branches tombe à 98,9 % (94 / 95) : la branche
« compteur déjà au maximum » de `sat_inc()` n'est plus exécutée. La mesure
détecte donc bien un test manquant.

## Limites

- 100 % de couverture prouve que tout le code a été **exécuté** par les tests,
  pas qu'il est **correct** : ce sont les `TEST_ASSERT` qui vérifient le
  comportement. Le test de mutation de l'étape 4 (`>` remplacé par `>=`)
  complète cette mesure.
- La couverture ne détecte pas une fonctionnalité **absente** du code ;
  c'est le rôle de la traçabilité exigences → tests (étape 12).
