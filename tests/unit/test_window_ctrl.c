/**
 * @file    test_window_ctrl.c
 * @brief   Tests unitaires de la logique du lève-vitre (ASPICE SWE.4).
 *
 * Convention de nommage :
 *   test_REQxxx_<comportement>   -> vérifie l'exigence REQ-xxx
 *   test_DES_<comportement>      -> vérifie un choix de conception
 *                                   (docs/window_ctrl_design.md)
 *   test_ROB_<comportement>      -> robustesse du code (pointeurs, limites)
 *
 * Chaque test suit le schéma Arrange / Act / Assert :
 *   préparer les entrées, exécuter des cycles, vérifier les sorties.
 */
#include "unity.h"
#include "window_ctrl.h"

/* ------------------------------------------------------------------------- */
/*  Outils de test                                                            */
/* ------------------------------------------------------------------------- */

#define MS_TO_CYCLES(ms) ((ms) / WINDOW_CTRL_CYCLE_MS)

static WindowCtrl_t        ctx;
static WindowCtrlInputs_t  in;
static WindowCtrlOutputs_t out;

/** Exécute n cycles, avec le message 0x100 reçu à chaque cycle. */
static void run_cycles(uint32_t n)
{
    uint32_t i;
    for (i = 0U; i < n; i++)
    {
        in.buttons_msg_received = true;
        window_ctrl_step(&ctx, &in, &out);
    }
}

/** Exécute n cycles SANS recevoir le message 0x100. */
static void run_cycles_without_msg(uint32_t n)
{
    uint32_t i;
    for (i = 0U; i < n; i++)
    {
        in.buttons_msg_received = false;
        window_ctrl_step(&ctx, &in, &out);
    }
}

/** Appelée par Unity avant CHAQUE test : point de départ identique. */
void setUp(void)
{
    window_ctrl_init(&ctx);
    in.btn_up               = false;
    in.btn_down             = false;
    in.buttons_msg_received = true;
    in.motor_current_ma     = 500U;  /* courant normal en mouvement */
    in.position_pct         = 50U;   /* vitre à mi-course           */
}

/** Appelée par Unity après chaque test. */
void tearDown(void)
{
}

/* ------------------------------------------------------------------------- */
/*  Initialisation                                                            */
/* ------------------------------------------------------------------------- */

void test_DES_init_moteur_arrete_mode_normal(void)
{
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
    TEST_ASSERT_FALSE(out.comm_loss_active);
}

/* ------------------------------------------------------------------------- */
/*  REQ-001 / REQ-002 : commande de base                                      */
/* ------------------------------------------------------------------------- */

void test_REQ001_bouton_monter_commande_montee_au_premier_cycle(void)
{
    in.btn_up = true;
    run_cycles(1U);   /* 1 cycle = 10 ms < 20 ms exigées */
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

void test_REQ001_relachement_arrete_la_montee(void)
{
    in.btn_up = true;
    run_cycles(5U);
    in.btn_up = false;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ002_bouton_descendre_commande_descente_au_premier_cycle(void)
{
    in.btn_down = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

void test_REQ002_relachement_arrete_la_descente(void)
{
    in.btn_down = true;
    run_cycles(5U);
    in.btn_down = false;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

/* ------------------------------------------------------------------------- */
/*  REQ-003 : ordres contradictoires                                          */
/* ------------------------------------------------------------------------- */

void test_REQ003_deux_boutons_depuis_arret_ne_demarrent_pas(void)
{
    in.btn_up   = true;
    in.btn_down = true;
    run_cycles(10U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ003_deux_boutons_pendant_montee_arretent(void)
{
    in.btn_up = true;
    run_cycles(5U);
    in.btn_down = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ003_deux_boutons_pendant_descente_arretent(void)
{
    in.btn_down = true;
    run_cycles(5U);
    in.btn_up = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

/* ------------------------------------------------------------------------- */
/*  REQ-004 : mode automatique                                                */
/* ------------------------------------------------------------------------- */

void test_REQ004_appui_250ms_pas_de_mode_auto(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(250U));
    in.btn_up = false;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

void test_REQ004_appui_300ms_exactement_pas_de_mode_auto(void)
{
    /* Limite : l'exigence dit "plus de 300 ms". */
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(300U));
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

void test_REQ004_appui_310ms_active_mode_auto(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(310U));
    TEST_ASSERT_EQUAL(MODE_AUTO, out.mode);
}

void test_REQ004_auto_montee_continue_apres_relachement(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_up = false;
    run_cycles(20U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_AUTO, out.mode);
}

void test_REQ004_auto_descente_continue_apres_relachement(void)
{
    in.btn_down = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_down = false;
    run_cycles(20U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_AUTO, out.mode);
}

void test_REQ004_auto_montee_jusqu_en_butee(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_up = false;
    in.position_pct = 100U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

void test_REQ004_auto_descente_jusqu_en_butee(void)
{
    in.btn_down = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_down = false;
    in.position_pct = 0U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

/* ------------------------------------------------------------------------- */
/*  REQ-005 : anti-pincement                                                  */
/* ------------------------------------------------------------------------- */

void test_REQ005_courant_2100mA_en_montee_inverse_le_moteur(void)
{
    in.btn_up = true;
    run_cycles(3U);
    in.motor_current_ma = 2100U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_ANTI_PINCEMENT, out.mode);
}

void test_REQ005_courant_1900mA_en_montee_pas_d_inversion(void)
{
    in.btn_up = true;
    run_cycles(3U);
    in.motor_current_ma = 1900U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
}

void test_REQ005_courant_2000mA_exactement_pas_d_inversion(void)
{
    /* Limite : l'exigence dit "dépasse 2000 mA". */
    in.btn_up = true;
    run_cycles(3U);
    in.motor_current_ma = 2000U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
}

void test_REQ005_anti_pincement_actif_aussi_en_mode_auto(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_up = false;
    in.motor_current_ma = 2100U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MODE_ANTI_PINCEMENT, out.mode);
}

void test_REQ005_recul_de_10_pourcent_puis_arret(void)
{
    in.btn_up = true;
    run_cycles(3U);
    in.motor_current_ma = 2100U;   /* obstacle détecté à 50 % */
    run_cycles(1U);
    in.motor_current_ma = 500U;

    in.position_pct = 41U;         /* pas encore 10 % de recul */
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);

    in.position_pct = 40U;         /* 10 % de recul atteint */
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ005_recul_limite_a_zero_pres_de_la_butee_basse(void)
{
    in.position_pct = 5U;
    in.btn_up = true;
    run_cycles(3U);
    in.motor_current_ma = 2100U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
    in.position_pct = 0U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ005_courant_eleve_en_descente_ignore(void)
{
    /* L'anti-pincement ne concerne que la montée. */
    in.btn_down = true;
    run_cycles(3U);
    in.motor_current_ma = 2100U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

/* ------------------------------------------------------------------------- */
/*  REQ-006 : fins de course                                                  */
/* ------------------------------------------------------------------------- */

void test_REQ006_arret_en_montee_a_100_pourcent(void)
{
    in.btn_up = true;
    run_cycles(3U);
    in.position_pct = 100U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ006_arret_en_descente_a_0_pourcent(void)
{
    in.btn_down = true;
    run_cycles(3U);
    in.position_pct = 0U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ006_continue_a_99_pourcent(void)
{
    in.btn_up = true;
    in.position_pct = 99U;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
}

void test_REQ006_pas_de_montee_si_deja_fermee(void)
{
    in.position_pct = 100U;
    in.btn_up = true;
    run_cycles(5U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_REQ006_pas_de_descente_si_deja_ouverte(void)
{
    in.position_pct = 0U;
    in.btn_down = true;
    run_cycles(5U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

/* ------------------------------------------------------------------------- */
/*  REQ-007 : perte du message boutons                                        */
/* ------------------------------------------------------------------------- */

void test_REQ007_absence_490ms_pas_de_mode_degrade(void)
{
    in.btn_up = true;
    run_cycles(1U);
    run_cycles_without_msg(MS_TO_CYCLES(490U));
    /* Le bouton reste appuyé > 300 ms : le mode AUTO est normal (REQ-004).
       Ce qui compte ici : pas de mode dégradé, le moteur tourne encore. */
    TEST_ASSERT_NOT_EQUAL(MODE_DEGRADE, out.mode);
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
    TEST_ASSERT_FALSE(out.comm_loss_active);
}

void test_REQ007_absence_500ms_mode_degrade_moteur_arrete(void)
{
    in.btn_up = true;
    run_cycles(1U);
    run_cycles_without_msg(MS_TO_CYCLES(500U));
    TEST_ASSERT_EQUAL(MODE_DEGRADE, out.mode);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
    TEST_ASSERT_TRUE(out.comm_loss_active);
}

void test_REQ007_message_recu_remet_le_compteur_a_zero(void)
{
    run_cycles_without_msg(MS_TO_CYCLES(400U));
    run_cycles(1U);                               /* un message arrive */
    run_cycles_without_msg(MS_TO_CYCLES(400U));   /* 400 ms : pas de défaut */
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
}

void test_REQ007_mode_degrade_ignore_les_boutons(void)
{
    run_cycles_without_msg(MS_TO_CYCLES(600U));
    in.btn_down = true;
    run_cycles_without_msg(10U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

/* ------------------------------------------------------------------------- */
/*  Choix de conception (docs/window_ctrl_design.md)                          */
/* ------------------------------------------------------------------------- */

void test_DES_auto_montee_stoppee_par_bouton_descendre(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_up = false;
    run_cycles(5U);
    in.btn_down = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_DES_auto_descente_stoppee_par_bouton_monter(void)
{
    in.btn_down = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_down = false;
    run_cycles(5U);
    in.btn_up = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_DES_apres_arret_auto_il_faut_relacher_les_boutons(void)
{
    in.btn_up = true;
    run_cycles(MS_TO_CYCLES(350U));
    in.btn_up = false;
    run_cycles(5U);
    in.btn_down = true;            /* arrête l'auto ...                  */
    run_cycles(10U);               /* ... et maintenu : ne doit pas
                                      déclencher de descente            */
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);

    in.btn_down = false;           /* relâché puis appuyé à nouveau     */
    run_cycles(1U);
    in.btn_down = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
}

void test_DES_boutons_ignores_pendant_anti_pincement(void)
{
    in.btn_up = true;
    run_cycles(3U);
    in.motor_current_ma = 2100U;
    run_cycles(1U);
    in.motor_current_ma = 500U;
    in.position_pct = 45U;         /* recul en cours, bouton toujours appuyé */
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_DESCENTE, out.motor_cmd);
}

void test_DES_apres_anti_pincement_bouton_maintenu_ne_remonte_pas(void)
{
    in.btn_up = true;              /* le conducteur garde le doigt appuyé */
    run_cycles(3U);
    in.motor_current_ma = 2100U;
    run_cycles(1U);
    in.motor_current_ma = 500U;
    in.position_pct = 40U;         /* recul terminé */
    run_cycles(10U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

void test_DES_retour_communication_attend_relachement(void)
{
    in.btn_up = true;
    run_cycles_without_msg(MS_TO_CYCLES(600U));   /* mode dégradé       */
    run_cycles(5U);                               /* messages revenus,
                                                     bouton toujours appuyé */
    TEST_ASSERT_EQUAL(MODE_NORMAL, out.mode);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
    TEST_ASSERT_FALSE(out.comm_loss_active);

    in.btn_up = false;
    run_cycles(1U);
    in.btn_up = true;
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_MONTEE, out.motor_cmd);
}

void test_DES_position_hors_plage_traitee_comme_100_pourcent(void)
{
    in.btn_up = true;
    run_cycles(3U);
    in.position_pct = 150U;        /* capteur défaillant */
    run_cycles(1U);
    TEST_ASSERT_EQUAL(MOTOR_CMD_ARRET, out.motor_cmd);
}

/* ------------------------------------------------------------------------- */
/*  Robustesse du code                                                        */
/* ------------------------------------------------------------------------- */

void test_ROB_pointeurs_nuls_ne_plantent_pas(void)
{
    window_ctrl_init(NULL);
    window_ctrl_step(NULL, &in, &out);
    window_ctrl_step(&ctx, NULL, &out);
    window_ctrl_step(&ctx, &in, NULL);
    TEST_PASS();
}

void test_ROB_compteurs_satures_sur_tres_longue_duree(void)
{
    /* 70 000 cycles > 65 535 : les compteurs 16 bits ne doivent pas
       repasser à zéro (sinon le mode dégradé disparaîtrait). */
    run_cycles_without_msg(70000U);
    TEST_ASSERT_EQUAL(MODE_DEGRADE, out.mode);

    setUp();
    in.btn_up = true;
    in.position_pct = 50U;
    run_cycles(70000U);
    TEST_ASSERT_EQUAL(MODE_AUTO, out.mode);
}

/* ------------------------------------------------------------------------- */
/*  Programme principal                                                       */
/* ------------------------------------------------------------------------- */

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_DES_init_moteur_arrete_mode_normal);

    RUN_TEST(test_REQ001_bouton_monter_commande_montee_au_premier_cycle);
    RUN_TEST(test_REQ001_relachement_arrete_la_montee);
    RUN_TEST(test_REQ002_bouton_descendre_commande_descente_au_premier_cycle);
    RUN_TEST(test_REQ002_relachement_arrete_la_descente);

    RUN_TEST(test_REQ003_deux_boutons_depuis_arret_ne_demarrent_pas);
    RUN_TEST(test_REQ003_deux_boutons_pendant_montee_arretent);
    RUN_TEST(test_REQ003_deux_boutons_pendant_descente_arretent);

    RUN_TEST(test_REQ004_appui_250ms_pas_de_mode_auto);
    RUN_TEST(test_REQ004_appui_300ms_exactement_pas_de_mode_auto);
    RUN_TEST(test_REQ004_appui_310ms_active_mode_auto);
    RUN_TEST(test_REQ004_auto_montee_continue_apres_relachement);
    RUN_TEST(test_REQ004_auto_descente_continue_apres_relachement);
    RUN_TEST(test_REQ004_auto_montee_jusqu_en_butee);
    RUN_TEST(test_REQ004_auto_descente_jusqu_en_butee);

    RUN_TEST(test_REQ005_courant_2100mA_en_montee_inverse_le_moteur);
    RUN_TEST(test_REQ005_courant_1900mA_en_montee_pas_d_inversion);
    RUN_TEST(test_REQ005_courant_2000mA_exactement_pas_d_inversion);
    RUN_TEST(test_REQ005_anti_pincement_actif_aussi_en_mode_auto);
    RUN_TEST(test_REQ005_recul_de_10_pourcent_puis_arret);
    RUN_TEST(test_REQ005_recul_limite_a_zero_pres_de_la_butee_basse);
    RUN_TEST(test_REQ005_courant_eleve_en_descente_ignore);

    RUN_TEST(test_REQ006_arret_en_montee_a_100_pourcent);
    RUN_TEST(test_REQ006_arret_en_descente_a_0_pourcent);
    RUN_TEST(test_REQ006_continue_a_99_pourcent);
    RUN_TEST(test_REQ006_pas_de_montee_si_deja_fermee);
    RUN_TEST(test_REQ006_pas_de_descente_si_deja_ouverte);

    RUN_TEST(test_REQ007_absence_490ms_pas_de_mode_degrade);
    RUN_TEST(test_REQ007_absence_500ms_mode_degrade_moteur_arrete);
    RUN_TEST(test_REQ007_message_recu_remet_le_compteur_a_zero);
    RUN_TEST(test_REQ007_mode_degrade_ignore_les_boutons);

    RUN_TEST(test_DES_auto_montee_stoppee_par_bouton_descendre);
    RUN_TEST(test_DES_auto_descente_stoppee_par_bouton_monter);
    RUN_TEST(test_DES_apres_arret_auto_il_faut_relacher_les_boutons);
    RUN_TEST(test_DES_boutons_ignores_pendant_anti_pincement);
    RUN_TEST(test_DES_apres_anti_pincement_bouton_maintenu_ne_remonte_pas);
    RUN_TEST(test_DES_retour_communication_attend_relachement);
    RUN_TEST(test_DES_position_hors_plage_traitee_comme_100_pourcent);

    RUN_TEST(test_ROB_pointeurs_nuls_ne_plantent_pas);
    RUN_TEST(test_ROB_compteurs_satures_sur_tres_longue_duree);

    return UNITY_END();
}
