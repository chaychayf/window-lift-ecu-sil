# Conformité MISRA C:2012 – code de l'ECU

## Résultat

| Élément | Valeur |
|---|---|
| Code analysé | `ecu/src/` (`window_ctrl.c`, `window_ctrl.h`) |
| Outil | cppcheck 2.13 + addon `misra.py` |
| Commande | `make misra` (échoue au moindre écart non justifié) |
| Écarts restants | **0** |
| Dérogations | **aucune** |

## Écarts trouvés et corrigés

| Règle / contrôle | Catégorie | Constat | Correction |
|---|---|---|---|
| MISRA C:2012 **15.5** | Advisory | `window_ctrl_step()` avait un `return` anticipé (deux points de sortie). | Le corps est déplacé dans `step_checked()` ; la fonction publique n'appelle ce corps que si tous les pointeurs sont valides. Un seul point de sortie. |
| cppcheck `unsignedLessThanZero` | Style | `pos <= 0` avec `pos` non signé : la partie `< 0` est toujours fausse. | Remplacé par `pos == WINDOW_CTRL_POS_MIN_PCT`, avec un commentaire. |

Les 40 tests unitaires et la couverture MC/DC à 100 % ont été revérifiés après
ces corrections.

## Contrôle désactivé

| Contrôle | Raison | Fin prévue |
|---|---|---|
| cppcheck `unusedFunction` | `window_ctrl_init()` et `window_ctrl_step()` ne sont appelées que par les tests, qui ne font pas partie de l'analyse. Faux positif. | Étape 8 : `main.c` appellera ces fonctions, le contrôle sera réactivé. |

## Vérification que l'analyse est fiable

Un `return` anticipé et un `if` sans accolades ont été introduits
volontairement dans `window_ctrl.c` : `make misra` a signalé la règle 15.5 et
a échoué. Le code a ensuite été restauré.

## Limites de l'outil

- L'addon MISRA de cppcheck est **gratuit mais non certifié**. Il ne vérifie
  qu'une partie des règles, et les règles dites « indécidables » ne peuvent
  pas être prouvées automatiquement. Dans l'industrie, on utilise des outils
  qualifiés (Polyspace, Helix QAC, PC-lint Plus, cppcheck Premium…) complétés
  par une revue de code.
- Le texte des règles MISRA est protégé par le droit d'auteur : les messages
  n'affichent que le numéro de la règle. Le document officiel s'achète sur
  misra.org.uk.

## Modèle de dérogation (pour la suite du projet)

Quand un écart est volontairement conservé, il doit être justifié ici :

| ID | Règle | Fichier:ligne | Justification | Mesure compensatoire | Validé par |
|---|---|---|---|---|---|
| DEV-001 | *ex. 11.3* | *can_if.c:42* | *cast requis par l'API SocketCAN* | *revue + test d'intégration* | *nom, date* |
