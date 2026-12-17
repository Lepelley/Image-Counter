// ============================================================================
// Tests des valeurs par defaut et des conversions secondes <-> millisecondes
// (garde-fous sur les changements recents : cooldown 10 s, saisie en secondes)
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"

namespace {

// Reproduit la regle de conversion utilisee par SettingsDialog :
// l'utilisateur saisit des secondes decimales, on stocke des ms entieres.
int secondsToMs(double seconds) {
    return static_cast<int>(seconds * 1000.0 + 0.5);
}

double msToSeconds(int ms) {
    return ms / 1000.0;
}

// Bornes affichees dans l'interface
constexpr double kIntervalMinSec = 0.05;
constexpr double kIntervalMaxSec = 5.0;
constexpr double kCooldownMinSec = 0.0;
constexpr double kCooldownMaxSec = 300.0;

bool intervalValide(double sec) {
    return sec >= kIntervalMinSec && sec <= kIntervalMaxSec;
}

bool cooldownValide(double sec) {
    return sec >= kCooldownMinSec && sec <= kCooldownMaxSec;
}

} // namespace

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
    CHECK_EQ(secondsToMs(0.5), 500);
    CHECK_EQ(secondsToMs(0.05), 50);
    CHECK_EQ(secondsToMs(1.0), 1000);
    CHECK_EQ(secondsToMs(1.5), 1500);
    CHECK_EQ(secondsToMs(10.0), 10000);
    CHECK_EQ(secondsToMs(300.0), 300000);
    CHECK_EQ(secondsToMs(0.0), 0);
}

TEST(conversion_ms_vers_secondes) {
    CHECK_NEAR(msToSeconds(500), 0.5, 1e-9);
    CHECK_NEAR(msToSeconds(10000), 10.0, 1e-9);
    CHECK_NEAR(msToSeconds(50), 0.05, 1e-9);
}

TEST(aller_retour_de_conversion_sans_perte) {
    const int valeurs[] = {50, 100, 500, 1000, 1500, 10000, 60000, 300000};
    for (int ms : valeurs) {
        CHECK_EQ(secondsToMs(msToSeconds(ms)), ms);
    }
}

TEST(bornes_de_validation_de_l_intervalle) {
    CHECK(intervalValide(0.05));
    CHECK(intervalValide(0.5));
    CHECK(intervalValide(5.0));
    CHECK(!intervalValide(0.04));
    CHECK(!intervalValide(5.1));
    CHECK(!intervalValide(0.0));
}

TEST(bornes_de_validation_du_cooldown) {
    CHECK(cooldownValide(0.0));
    CHECK(cooldownValide(10.0));
    CHECK(cooldownValide(300.0));
    CHECK(!cooldownValide(300.1));
    CHECK(!cooldownValide(-1.0));
}

TEST(le_cooldown_par_defaut_respecte_les_bornes) {
    DetectionConfig cfg;
    CHECK(cooldownValide(msToSeconds(cfg.cooldownMs)));
    CHECK(intervalValide(msToSeconds(cfg.scanIntervalMs)));
}

// Reproduit la logique de cooldown du scanThread :
// une detection n'incremente le compteur que si le delai est ecoule.
TEST(logique_de_cooldown) {
    const int cooldownMs = 10000;
    unsigned long long derniereDetection = 0;
    int compteur = 0;
    const int pas = 1;

    auto tenterDetection = [&](unsigned long long maintenant) {
        if (maintenant - derniereDetection >= static_cast<unsigned long long>(cooldownMs)) {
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

TEST(pas_du_compteur_applique_a_chaque_detection) {
    DetectionConfig cfg;
    cfg.counterStep = 5;

    int compteur = 0;
    for (int i = 0; i < 3; ++i) compteur += cfg.counterStep;
    CHECK_EQ(compteur, 15);
}
