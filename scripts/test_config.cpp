// ============================================================================
// Tests des valeurs par defaut et des regles de temps (conversion secondes <->
// millisecondes, saisie utilisateur, bornes, cooldown).
//
// Les regles de temps viennent du module Timing, le meme code que celui utilise
// par SettingsDialog (saisie et validation) et par le thread de scan (cooldown).
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"
#include "Timing.h"
#include "Counting.h"
#include <climits>

TEST(valeurs_par_defaut_de_la_config) {
    DetectionConfig cfg;
    CHECK_NEAR(cfg.threshold, 0.85, 1e-9);
    CHECK_EQ(cfg.scanIntervalMs, 500);      // 0.5 s
    CHECK_EQ(cfg.cooldownMs, 10000);        // 10 s (nouvelle valeur par defaut)
    CHECK_EQ(cfg.counterStep, 1);
    CHECK_EQ(cfg.detectMultiple, false);
    CHECK_EQ(cfg.useGrayscale, false);
    CHECK_EQ(cfg.matchMethod, 0);
}

TEST(zone_de_capture_par_defaut_est_la_fenetre_entiere) {
    CaptureRegion region;
    CHECK_EQ(region.useFullWindow, true);
    CHECK_EQ(region.width, 0);
    CHECK_EQ(region.height, 0);
}

TEST(conversion_secondes_vers_ms) {
    CHECK_EQ(Timing::secondsToMs(0.5), 500);
    CHECK_EQ(Timing::secondsToMs(0.05), 50);
    CHECK_EQ(Timing::secondsToMs(1.0), 1000);
    CHECK_EQ(Timing::secondsToMs(1.5), 1500);
    CHECK_EQ(Timing::secondsToMs(10.0), 10000);
    CHECK_EQ(Timing::secondsToMs(300.0), 300000);
    CHECK_EQ(Timing::secondsToMs(0.0), 0);
}

TEST(conversion_ms_vers_secondes) {
    CHECK_NEAR(Timing::msToSeconds(500), 0.5, 1e-9);
    CHECK_NEAR(Timing::msToSeconds(10000), 10.0, 1e-9);
    CHECK_NEAR(Timing::msToSeconds(50), 0.05, 1e-9);
}

TEST(aller_retour_de_conversion_sans_perte) {
    const int valeurs[] = {50, 100, 500, 1000, 1500, 10000, 60000, 300000};
    for (int ms : valeurs) {
        CHECK_EQ(Timing::secondsToMs(Timing::msToSeconds(ms)), ms);
    }
}

// Regression : la conversion tronquait (32.3 s donnait 32299 ms). On parcourt
// toute la plage de saisie de l'interface : 0.01 s pres pour l'intervalle,
// 0.1 s pres pour le cooldown.
TEST(conversion_arrondit_au_lieu_de_tronquer) {
    CHECK_EQ(Timing::secondsToMs(32.3), 32300);
    CHECK_EQ(Timing::secondsToMs(2.01), 2010);

    for (int centiemes = 5; centiemes <= 500; ++centiemes) {
        CHECK_EQ(Timing::secondsToMs(centiemes / 100.0), centiemes * 10);
    }
    for (int dixiemes = 0; dixiemes <= 3000; ++dixiemes) {
        CHECK_EQ(Timing::secondsToMs(dixiemes / 10.0), dixiemes * 100);
    }
}

TEST(bornes_de_validation_de_l_intervalle) {
    CHECK(Timing::isScanIntervalValid(0.05));
    CHECK(Timing::isScanIntervalValid(0.5));
    CHECK(Timing::isScanIntervalValid(5.0));
    CHECK(!Timing::isScanIntervalValid(0.04));
    CHECK(!Timing::isScanIntervalValid(5.1));
    CHECK(!Timing::isScanIntervalValid(0.0));
}

TEST(bornes_de_validation_du_cooldown) {
    CHECK(Timing::isCooldownValid(0.0));
    CHECK(Timing::isCooldownValid(10.0));
    CHECK(Timing::isCooldownValid(300.0));
    CHECK(!Timing::isCooldownValid(300.1));
    CHECK(!Timing::isCooldownValid(-1.0));
}

TEST(le_cooldown_par_defaut_respecte_les_bornes) {
    DetectionConfig cfg;
    CHECK(Timing::isCooldownValid(Timing::msToSeconds(cfg.cooldownMs)));
    CHECK(Timing::isScanIntervalValid(Timing::msToSeconds(cfg.scanIntervalMs)));
}

// ---------------------------------------------------------------------------
// Saisie utilisateur
// ---------------------------------------------------------------------------
TEST(saisie_en_secondes_accepte_point_et_virgule) {
    auto point = Timing::parseSeconds(L"0.5");
    auto virgule = Timing::parseSeconds(L"0,5");
    CHECK(point.has_value());
    CHECK(virgule.has_value());
    CHECK_NEAR(point.value_or(-1), 0.5, 1e-9);
    CHECK_NEAR(virgule.value_or(-1), 0.5, 1e-9);

    auto entier = Timing::parseSeconds(L"10");
    CHECK(entier.has_value());
    CHECK_NEAR(entier.value_or(-1), 10.0, 1e-9);

    auto espaces = Timing::parseSeconds(L"  2,5  ");
    CHECK(espaces.has_value());
    CHECK_NEAR(espaces.value_or(-1), 2.5, 1e-9);
}

// Regression : "abc" ou "0,5" etaient lus comme 0 par _wtof, et un cooldown
// de 0 passait la validation sans erreur.
TEST(saisie_en_secondes_refuse_les_textes_invalides) {
    CHECK(!Timing::parseSeconds(L"").has_value());
    CHECK(!Timing::parseSeconds(L"   ").has_value());
    CHECK(!Timing::parseSeconds(L"abc").has_value());
    CHECK(!Timing::parseSeconds(L"10 s").has_value());
    CHECK(!Timing::parseSeconds(L"1.2.3").has_value());
    CHECK(!Timing::parseSeconds(L"--5").has_value());
}

TEST(saisie_negative_est_lue_puis_refusee_par_les_bornes) {
    auto valeur = Timing::parseSeconds(L"-1");
    CHECK(valeur.has_value());
    CHECK(!Timing::isCooldownValid(valeur.value_or(0)));
    CHECK(!Timing::isScanIntervalValid(valeur.value_or(0)));
}

// ---------------------------------------------------------------------------
// Cooldown : une detection n'incremente le compteur que si le delai est ecoule
// ---------------------------------------------------------------------------
TEST(logique_de_cooldown) {
    const int cooldownMs = 10000;
    ULONGLONG derniereDetection = 0;
    int compteur = 0;
    const int pas = 1;

    auto tenterDetection = [&](ULONGLONG maintenant) {
        if (Timing::cooldownElapsed(maintenant, derniereDetection, cooldownMs)) {
            derniereDetection = maintenant;
            compteur += pas;
            return true;
        }
        return false;
    };

    CHECK(tenterDetection(20000));          // premiere detection acceptee
    CHECK(!tenterDetection(25000));         // 5 s plus tard -> refusee
    CHECK(!tenterDetection(29999));         // 9,999 s -> refusee
    CHECK(tenterDetection(30000));          // 10 s pile -> acceptee
    CHECK_EQ(compteur, 2);
}

TEST(cooldown_nul_ne_bloque_jamais) {
    CHECK(Timing::cooldownElapsed(1000, 1000, 0));
    CHECK(Timing::cooldownElapsed(1000, 999, 0));
    CHECK(Timing::cooldownElapsed(1000, 1000, -5));   // valeur invalide : pas de blocage
}

TEST(pas_du_compteur_applique_a_chaque_detection) {
    int compteur = 0;
    for (int i = 0; i < 3; ++i) compteur = Counting::afterDetection(compteur, 5);
    CHECK_EQ(compteur, 15);
    CHECK_EQ(Counting::afterDetection(0, 1), 1);
    CHECK_EQ(Counting::afterDetection(41, 1), 42);
}

TEST(pas_du_compteur_aux_bornes) {
    CHECK_EQ(Counting::afterDetection(0, 1000), 1000);
    CHECK_EQ(Counting::afterDetection(10, 1), 11);
    // Un pas hors bornes est ramene dans les bornes (jamais 0, jamais negatif)
    CHECK_EQ(Counting::afterDetection(10, 0), 11);        // pas nul : pas par defaut
    CHECK_EQ(Counting::afterDetection(10, -5), 5);        // pas negatif : decremente
    CHECK_EQ(Counting::afterDetection(10, -5000), -990);  // ramene a -1000
    CHECK_EQ(Counting::afterDetection(10, 5000), 1010);
    CHECK_EQ(Counting::clampStep(0), 1);
    CHECK_EQ(Counting::clampStep(-1), -1);
    CHECK_EQ(Counting::clampStep(-1000), -1000);
    CHECK_EQ(Counting::clampStep(-1001), -1000);
    CHECK_EQ(Counting::clampStep(1001), 1000);
    CHECK_EQ(Counting::clampStep(4000000000LL), 1000);   // saisie enorme (unsigned)
    CHECK(Counting::isStepValid(1));
    CHECK(Counting::isStepValid(1000));
    CHECK(Counting::isStepValid(-1));
    CHECK(Counting::isStepValid(-1000));
    CHECK(!Counting::isStepValid(-1001));
    CHECK(!Counting::isStepValid(0));
    CHECK(!Counting::isStepValid(1001));
}

TEST(compteur_ne_deborde_jamais) {
    CHECK_EQ(Counting::afterDetection(INT_MAX, 1), INT_MAX);
    CHECK_EQ(Counting::afterDetection(INT_MAX - 3, 1000), INT_MAX);
    CHECK_EQ(Counting::afterDetection(INT_MAX - 1000, 1000), INT_MAX);
    CHECK_EQ(Counting::afterDetection(INT_MIN, -1), INT_MIN);
    CHECK_EQ(Counting::afterDetection(INT_MIN + 5, -1000), INT_MIN);
    CHECK_EQ(Counting::increment(INT_MAX), INT_MAX);
    CHECK_EQ(Counting::decrement(INT_MIN), INT_MIN);
    CHECK_EQ(Counting::decrement(INT_MIN + 1), INT_MIN);
}

TEST(pas_negatif_decremente_a_chaque_detection) {
    int compteur = 3;
    for (int i = 0; i < 4; ++i) compteur = Counting::afterDetection(compteur, -2);
    CHECK_EQ(compteur, -5);                               // 3 -> 1 -> -1 -> -3 -> -5
}

TEST(pas_du_compteur_affichage) {
    CHECK(Counting::stepLabel(1) == L"(+1)");
    CHECK(Counting::stepLabel(25) == L"(+25)");
    CHECK(Counting::stepLabel(-5) == L"(-5)");
    CHECK(Counting::stepLabel(-1000) == L"(-1000)");
}

TEST(compteur_negatif_est_autorise) {
    CHECK_EQ(Counting::decrement(0), -1);
    CHECK_EQ(Counting::decrement(-1), -2);
    CHECK_EQ(Counting::increment(-1), 0);
    CHECK_EQ(Counting::afterDetection(-50, 3), -47);
    CHECK_EQ(Counting::afterDetection(-2, 5), 3);       // repasse par zero
}

TEST(compteur_saisie_accepte_les_entiers_relatifs) {
    CHECK_EQ(Counting::parse(L"42").value_or(-999), 42);
    CHECK_EQ(Counting::parse(L"0").value_or(-999), 0);
    CHECK_EQ(Counting::parse(L"-7").value_or(-999), -7);
    CHECK_EQ(Counting::parse(L"+7").value_or(-999), 7);
    CHECK_EQ(Counting::parse(L"  -12 \r\n").value_or(-999), -12);
    CHECK_EQ(Counting::parse(L"2147483647").value_or(-999), INT_MAX);
    CHECK_EQ(Counting::parse(L"-2147483648").value_or(-999), INT_MIN);
}

TEST(compteur_saisie_illisible_est_refusee) {
    // Avant, _wtoi transformait ces saisies en 0 et remettait le compteur a zero
    CHECK(!Counting::parse(L"").has_value());
    CHECK(!Counting::parse(L"   ").has_value());
    CHECK(!Counting::parse(L"abc").has_value());
    CHECK(!Counting::parse(L"12abc").has_value());
    CHECK(!Counting::parse(L"1 2").has_value());
    CHECK(!Counting::parse(L"-").has_value());
    CHECK(!Counting::parse(L"--5").has_value());
    CHECK(!Counting::parse(L"1.5").has_value());
    CHECK(!Counting::parse(L"2147483648").has_value());     // INT_MAX + 1
    CHECK(!Counting::parse(L"-2147483649").has_value());
    CHECK(!Counting::parse(L"99999999999999999999").has_value());
}

TEST(boutons_plus_et_moins_du_compteur) {
    CHECK_EQ(Counting::increment(0), 1);
    CHECK_EQ(Counting::increment(9), 10);
    CHECK_EQ(Counting::decrement(10), 9);
    CHECK_EQ(Counting::decrement(1), 0);
    CHECK_EQ(Counting::decrement(0), -1);         // on peut passer sous zero
}

TEST(pas_du_compteur_lu_dans_la_config_du_detecteur) {
    // Le pas vient bien de la config du detecteur, comme dans le thread de scan
    ImageDetector detecteur;
    DetectionConfig cfg;
    cfg.counterStep = 7;
    detecteur.setConfig(cfg);
    detecteur.setCounter(100);
    detecteur.setCounter(Counting::afterDetection(detecteur.getCounter(), detecteur.getConfig().counterStep));
    CHECK_EQ(detecteur.getCounter(), 107);
}
