/**
 * @file    window_ctrl.c
 * @brief   Logique du lève-vitre électrique (machine à états).
 *
 * Ordre de traitement à chaque cycle :
 *   1. surveillance de la communication          (REQ-007)
 *   2. mise à jour des durées d'appui            (REQ-004)
 *   3. transitions de la machine à états         (REQ-001 à REQ-004)
 *   4. contrôles de sécurité : anti-pincement    (REQ-005)
 *                              et fins de course (REQ-006)
 *   5. calcul des sorties
 *
 * Les contrôles de sécurité sont faits APRÈS les transitions, pour qu'aucun
 * ordre du conducteur ne puisse les contourner.
 */
#include "window_ctrl.h"

#include <stddef.h>

/* Conversions des durées en nombre de cycles. */
#define AUTO_CYCLES         (WINDOW_CTRL_AUTO_MS / WINDOW_CTRL_CYCLE_MS)
#define COMM_TIMEOUT_CYCLES (WINDOW_CTRL_COMM_TIMEOUT_MS / WINDOW_CTRL_CYCLE_MS)

/* ------------------------------------------------------------------------- */
/*  Fonctions internes                                                        */
/* ------------------------------------------------------------------------- */

/** Incrémente un compteur sans dépasser sa valeur maximale. */
static uint16_t sat_inc(uint16_t value)
{
    return (value < UINT16_MAX) ? (uint16_t)(value + 1U) : value;
}

static bool is_moving_up(WindowState_t state)
{
    return (state == STATE_MONTEE) || (state == STATE_AUTO_MONTEE);
}

static bool is_moving_down(WindowState_t state)
{
    return (state == STATE_DESCENTE) || (state == STATE_AUTO_DESCENTE);
}

/** Arrête le moteur et impose un relâchement des boutons avant tout nouvel
 *  ordre (évite un redémarrage involontaire avec un bouton resté appuyé). */
static void stop_and_wait_release(WindowCtrl_t *ctx)
{
    ctx->state        = STATE_ARRET;
    ctx->wait_release = true;
}

/** Étape 3 : transitions déclenchées par les boutons. */
static void process_buttons(WindowCtrl_t *ctx, bool up, bool down,
                            uint8_t pos)
{
    const bool only_up   = up && !down;
    const bool only_down = down && !up;

    switch (ctx->state)
    {
        case STATE_ARRET:
            if (!ctx->wait_release)
            {
                if (only_up && (pos < WINDOW_CTRL_POS_MAX_PCT))
                {
                    ctx->state = STATE_MONTEE;               /* REQ-001 */
                }
                else if (only_down && (pos > WINDOW_CTRL_POS_MIN_PCT))
                {
                    ctx->state = STATE_DESCENTE;             /* REQ-002 */
                }
                else
                {
                    /* aucun ordre, ou deux ordres contradictoires (REQ-003) */
                }
            }
            break;

        case STATE_MONTEE:
            if (!only_up)
            {
                ctx->state = STATE_ARRET;   /* relâché, ou les deux (REQ-003) */
            }
            else if (ctx->up_cycles > AUTO_CYCLES)
            {
                ctx->state = STATE_AUTO_MONTEE;              /* REQ-004 */
            }
            else
            {
                /* on continue à monter */
            }
            break;

        case STATE_DESCENTE:
            if (!only_down)
            {
                ctx->state = STATE_ARRET;
            }
            else if (ctx->down_cycles > AUTO_CYCLES)
            {
                ctx->state = STATE_AUTO_DESCENTE;            /* REQ-004 */
            }
            else
            {
                /* on continue à descendre */
            }
            break;

        case STATE_AUTO_MONTEE:
            if (down)
            {
                stop_and_wait_release(ctx);  /* bouton opposé : arrêt */
            }
            break;

        case STATE_AUTO_DESCENTE:
            if (up)
            {
                stop_and_wait_release(ctx);
            }
            break;

        case STATE_ANTI_PINCEMENT:
        case STATE_DEGRADE:
        default:
            /* les boutons sont ignorés dans ces états */
            break;
    }
}

/** Étape 4 : contrôles de sécurité, prioritaires sur les boutons. */
static void process_safety(WindowCtrl_t *ctx, uint16_t current_ma,
                           uint8_t pos)
{
    /* REQ-005 : anti-pincement, uniquement en montée. */
    if (is_moving_up(ctx->state) && (current_ma > WINDOW_CTRL_PINCH_MA))
    {
        ctx->state = STATE_ANTI_PINCEMENT;
        ctx->pinch_target_pct = (pos > WINDOW_CTRL_PINCH_BACK_PCT)
                              ? (uint8_t)(pos - WINDOW_CTRL_PINCH_BACK_PCT)
                              : (uint8_t)WINDOW_CTRL_POS_MIN_PCT;
    }

    /* Fin du recul anti-pincement. */
    if ((ctx->state == STATE_ANTI_PINCEMENT) && (pos <= ctx->pinch_target_pct))
    {
        stop_and_wait_release(ctx);
    }

    /* REQ-006 : fins de course. */
    if (is_moving_up(ctx->state) && (pos >= WINDOW_CTRL_POS_MAX_PCT))
    {
        ctx->state = STATE_ARRET;
    }
    /* pos est non signé et la butée basse vaut 0 : on teste l'égalité
       (un test "<= 0" sur un non signé est signalé par l'analyse statique). */
    if (is_moving_down(ctx->state) && (pos == WINDOW_CTRL_POS_MIN_PCT))
    {
        ctx->state = STATE_ARRET;
    }
}

/** Étape 5 : sorties calculées à partir de l'état. */
static void compute_outputs(const WindowCtrl_t *ctx, bool comm_lost,
                            WindowCtrlOutputs_t *out)
{
    switch (ctx->state)
    {
        case STATE_MONTEE:
            out->motor_cmd = MOTOR_CMD_MONTEE;
            out->mode      = MODE_NORMAL;
            break;
        case STATE_AUTO_MONTEE:
            out->motor_cmd = MOTOR_CMD_MONTEE;
            out->mode      = MODE_AUTO;
            break;
        case STATE_DESCENTE:
            out->motor_cmd = MOTOR_CMD_DESCENTE;
            out->mode      = MODE_NORMAL;
            break;
        case STATE_AUTO_DESCENTE:
            out->motor_cmd = MOTOR_CMD_DESCENTE;
            out->mode      = MODE_AUTO;
            break;
        case STATE_ANTI_PINCEMENT:
            out->motor_cmd = MOTOR_CMD_DESCENTE;
            out->mode      = MODE_ANTI_PINCEMENT;
            break;
        case STATE_DEGRADE:
            out->motor_cmd = MOTOR_CMD_ARRET;
            out->mode      = MODE_DEGRADE;
            break;
        case STATE_ARRET:
        default:
            out->motor_cmd = MOTOR_CMD_ARRET;
            out->mode      = MODE_NORMAL;
            break;
    }
    out->state            = ctx->state;
    out->comm_loss_active = comm_lost;
}

/** Corps du cycle ; les pointeurs ont déjà été vérifiés par l'appelant. */
static void step_checked(WindowCtrl_t *ctx,
                         const WindowCtrlInputs_t *in,
                         WindowCtrlOutputs_t *out)
{
    bool    comm_lost;
    uint8_t pos;

    /* Une position hors plage (capteur défaillant) est ramenée à 100 %. */
    pos = (in->position_pct > WINDOW_CTRL_POS_MAX_PCT)
        ? (uint8_t)WINDOW_CTRL_POS_MAX_PCT
        : in->position_pct;

    /* 1. Surveillance de la communication (REQ-007). */
    if (in->buttons_msg_received)
    {
        ctx->cycles_since_msg = 0U;
    }
    else
    {
        ctx->cycles_since_msg = sat_inc(ctx->cycles_since_msg);
    }
    comm_lost = (ctx->cycles_since_msg >= COMM_TIMEOUT_CYCLES);

    if (comm_lost)
    {
        ctx->state       = STATE_DEGRADE;   /* moteur arrêté (REQ-007) */
        ctx->up_cycles   = 0U;
        ctx->down_cycles = 0U;
    }
    else
    {
        /* Retour de la communication : on repart à l'arrêt, boutons relâchés. */
        if (ctx->state == STATE_DEGRADE)
        {
            stop_and_wait_release(ctx);
        }

        /* 2. Durées d'appui (REQ-004). */
        ctx->up_cycles   = in->btn_up   ? sat_inc(ctx->up_cycles)   : 0U;
        ctx->down_cycles = in->btn_down ? sat_inc(ctx->down_cycles) : 0U;

        if (ctx->wait_release && !in->btn_up && !in->btn_down)
        {
            ctx->wait_release = false;
        }

        /* 3. Transitions (REQ-001 à REQ-004). */
        process_buttons(ctx, in->btn_up, in->btn_down, pos);

        /* 4. Sécurité (REQ-005, REQ-006). */
        process_safety(ctx, in->motor_current_ma, pos);
    }

    /* 5. Sorties. */
    compute_outputs(ctx, comm_lost, out);
}

/* ------------------------------------------------------------------------- */
/*  API                                                                       */
/* ------------------------------------------------------------------------- */

void window_ctrl_init(WindowCtrl_t *ctx)
{
    if (ctx != NULL)
    {
        ctx->state            = STATE_ARRET;
        ctx->up_cycles        = 0U;
        ctx->down_cycles      = 0U;
        ctx->cycles_since_msg = 0U;
        ctx->pinch_target_pct = 0U;
        ctx->wait_release     = false;
    }
}

void window_ctrl_step(WindowCtrl_t *ctx,
                      const WindowCtrlInputs_t *in,
                      WindowCtrlOutputs_t *out)
{
    /* MISRA C:2012 règle 15.5 : un seul point de sortie, pas de return
       anticipé. Un pointeur nul rend l'appel sans effet. */
    if ((ctx != NULL) && (in != NULL) && (out != NULL))
    {
        step_checked(ctx, in, out);
    }
}
