/**
 * @file    window_ctrl.h
 * @brief   Logique du lève-vitre électrique (machine à états).
 *
 * Ce module ne contient AUCUN code de communication : il reçoit des entrées
 * déjà décodées (boutons, courant, position) et calcule des sorties
 * (commande moteur, mode). Il est appelé toutes les WINDOW_CTRL_CYCLE_MS.
 *
 * Cette séparation logique / communication permet de tester la logique
 * seule, avec des tests unitaires (étape 4), sans bus CAN.
 *
 * Exigences couvertes : REQ-001 à REQ-007 (voir requirements/requirements.yaml).
 */
#ifndef WINDOW_CTRL_H
#define WINDOW_CTRL_H

#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------------------- */
/*  Paramètres (issus des exigences)                                          */
/* ------------------------------------------------------------------------- */
#define WINDOW_CTRL_CYCLE_MS        (10U)    /* période d'appel de step()     */
#define WINDOW_CTRL_AUTO_MS         (300U)   /* REQ-004 : seuil appui long    */
#define WINDOW_CTRL_PINCH_MA        (2000U)  /* REQ-005 : seuil anti-pinc.    */
#define WINDOW_CTRL_PINCH_BACK_PCT  (10U)    /* REQ-005 : recul anti-pinc.    */
#define WINDOW_CTRL_COMM_TIMEOUT_MS (500U)   /* REQ-007 : perte message 0x100 */
#define WINDOW_CTRL_POS_MAX_PCT     (100U)   /* REQ-006 : vitre fermée        */
#define WINDOW_CTRL_POS_MIN_PCT     (0U)     /* REQ-006 : vitre ouverte       */

/* ------------------------------------------------------------------------- */
/*  Types                                                                     */
/* ------------------------------------------------------------------------- */

/** Commande envoyée au moteur (signal Motor_Cmd du message 0x200). */
typedef enum
{
    MOTOR_CMD_ARRET    = 0,
    MOTOR_CMD_MONTEE   = 1,
    MOTOR_CMD_DESCENTE = 2
} MotorCmd_t;

/** Mode de fonctionnement (signal Mode du message 0x200). */
typedef enum
{
    MODE_NORMAL         = 0,
    MODE_AUTO           = 1,
    MODE_DEGRADE        = 2,
    MODE_ANTI_PINCEMENT = 3
} WindowMode_t;

/** États internes de la machine à états. */
typedef enum
{
    STATE_ARRET = 0,          /* moteur arrêté, en attente d'un ordre       */
    STATE_MONTEE,             /* montée tant que le bouton est appuyé       */
    STATE_DESCENTE,           /* descente tant que le bouton est appuyé     */
    STATE_AUTO_MONTEE,        /* montée automatique jusqu'en butée          */
    STATE_AUTO_DESCENTE,      /* descente automatique jusqu'en butée        */
    STATE_ANTI_PINCEMENT,     /* obstacle détecté : la vitre redescend      */
    STATE_DEGRADE             /* perte de communication : moteur arrêté     */
} WindowState_t;

/** Entrées de la logique, rafraîchies à chaque cycle. */
typedef struct
{
    bool     btn_up;               /* Btn_Up   (0x100), dernière valeur reçue */
    bool     btn_down;             /* Btn_Down (0x100), dernière valeur reçue */
    bool     buttons_msg_received; /* true si un 0x100 valide est arrivé
                                      pendant ce cycle (REQ-007)            */
    uint16_t motor_current_ma;     /* Motor_Current   (0x101)               */
    uint8_t  position_pct;         /* Window_Position (0x101), 0..100 %     */
} WindowCtrlInputs_t;

/** Sorties de la logique. */
typedef struct
{
    MotorCmd_t    motor_cmd;        /* commande moteur                        */
    WindowMode_t  mode;             /* mode courant                           */
    WindowState_t state;            /* état interne (pour test / debug)       */
    bool          comm_loss_active; /* REQ-007/008 : perte du message 0x100   */
} WindowCtrlOutputs_t;

/** Contexte (mémoire) de la logique. Une instance par lève-vitre. */
typedef struct
{
    WindowState_t state;
    uint16_t      up_cycles;          /* durée d'appui Btn_Up, en cycles    */
    uint16_t      down_cycles;        /* durée d'appui Btn_Down, en cycles  */
    uint16_t      cycles_since_msg;   /* cycles depuis le dernier 0x100     */
    uint8_t       pinch_target_pct;   /* position où s'arrête le recul      */
    bool          wait_release;       /* attendre le relâchement des boutons
                                         avant d'accepter un nouvel ordre   */
} WindowCtrl_t;

/* ------------------------------------------------------------------------- */
/*  API                                                                       */
/* ------------------------------------------------------------------------- */

/**
 * @brief Initialise le contexte : moteur arrêté, mode normal.
 */
void window_ctrl_init(WindowCtrl_t *ctx);

/**
 * @brief Exécute un cycle de la logique (à appeler toutes les 10 ms).
 *
 * @param ctx  contexte initialisé par window_ctrl_init()
 * @param in   entrées du cycle
 * @param out  sorties calculées
 */
void window_ctrl_step(WindowCtrl_t *ctx,
                      const WindowCtrlInputs_t *in,
                      WindowCtrlOutputs_t *out);

#endif /* WINDOW_CTRL_H */
