# Conception de la logique du lève-vitre (`window_ctrl`)

## Principe

La logique est une **machine à états** appelée toutes les **10 ms** par
`window_ctrl_step()`. Elle ne connaît pas le bus CAN : elle reçoit des entrées
déjà décodées et produit des sorties. Elle peut donc être testée seule.

| Entrées (`WindowCtrlInputs_t`) | Sorties (`WindowCtrlOutputs_t`) |
|---|---|
| `btn_up`, `btn_down` (message 0x100) | `motor_cmd` : ARRET / MONTEE / DESCENTE |
| `buttons_msg_received` : un 0x100 est arrivé ce cycle | `mode` : NORMAL / AUTO / DEGRADE / ANTI_PINCEMENT |
| `motor_current_ma`, `position_pct` (message 0x101) | `comm_loss_active` : perte du message 0x100 |

## Machine à états

```mermaid
stateDiagram-v2
    [*] --> ARRET
    ARRET --> MONTEE : Btn_Up seul (REQ-001)
    ARRET --> DESCENTE : Btn_Down seul (REQ-002)
    MONTEE --> ARRET : relâché ou 2 boutons (REQ-003)
    DESCENTE --> ARRET : relâché ou 2 boutons (REQ-003)
    MONTEE --> AUTO_MONTEE : appui > 300 ms (REQ-004)
    DESCENTE --> AUTO_DESCENTE : appui > 300 ms (REQ-004)
    AUTO_MONTEE --> ARRET : Btn_Down ou 100 % (REQ-006)
    AUTO_DESCENTE --> ARRET : Btn_Up ou 0 % (REQ-006)
    MONTEE --> ANTI_PINCEMENT : courant > 2000 mA (REQ-005)
    AUTO_MONTEE --> ANTI_PINCEMENT : courant > 2000 mA (REQ-005)
    ANTI_PINCEMENT --> ARRET : recul de 10 % effectué
    ARRET --> DEGRADE : 0x100 absent 500 ms (REQ-007)
    DEGRADE --> ARRET : 0x100 de nouveau reçu
```

Tout état peut passer en `DEGRADE` (une seule flèche est dessinée pour la lisibilité).

## Ordre de traitement d'un cycle

1. Surveillance de la communication (REQ-007)
2. Mise à jour des durées d'appui (REQ-004)
3. Transitions déclenchées par les boutons (REQ-001 à REQ-004)
4. **Contrôles de sécurité** : anti-pincement (REQ-005) et fins de course (REQ-006)
5. Calcul des sorties

Les contrôles de sécurité passent **après** les boutons : aucun ordre du
conducteur ne peut les contourner.

## Choix de conception

Ces comportements ne sont pas imposés par les exigences ; ce sont des choix
documentés ici pour pouvoir être relus et testés.

| Choix | Raison |
|---|---|
| Après un anti-pincement, un arrêt d'auto par le bouton opposé ou un retour de communication, il faut **relâcher les boutons** avant un nouvel ordre. | Éviter qu'un bouton resté appuyé relance le moteur sans intention du conducteur. |
| Pendant l'anti-pincement et le mode dégradé, les boutons sont **ignorés**. | La sécurité est prioritaire sur le confort. |
| Une position reçue supérieure à 100 % est ramenée à 100 %. | Un capteur défaillant ne doit pas provoquer de montée au-delà de la butée. |
| On ne démarre pas une montée si la vitre est déjà à 100 % (ni une descente à 0 %). | Inutile de forcer le moteur en butée. |
| Le code défaut (DTC) n'est pas stocké ici : la logique signale seulement `comm_loss_active`. | Le stockage des DTC relève du module de diagnostic `uds.c` (étape 10). |
