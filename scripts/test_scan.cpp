// ============================================================================
// Tests du thread de scan (ImageDetector::scanThread) : le vrai thread, avec une
// source d'images factice a la place de la capture d'ecran. Verifie la
// detection, le cooldown, le pas, les reglages modifies en cours de route et
// l'arret du thread.
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"
#include "Timing.h"
#include <atomic>
#include <chrono>
#include <mutex>
#include <vector>

namespace {

cv::Mat sceneAvecMotif() {
    cv::Mat scene(240, 320, CV_8UC3, cv::Scalar(90, 90, 90));
    cv::rectangle(scene, cv::Rect(100, 80, 40, 40), cv::Scalar(20, 200, 40), cv::FILLED);
    cv::circle(scene, cv::Point(120, 100), 10, cv::Scalar(240, 30, 30), cv::FILLED);
    return scene;
}

cv::Mat motif() {
    return sceneAvecMotif()(cv::Rect(100, 80, 40, 40)).clone();
}

// Fond non uniforme (une image unie rend la correlation normalisee indefinie)
cv::Mat sceneSansMotif() {
    cv::Mat scene(240, 320, CV_8UC3, cv::Scalar(90, 90, 90));
    cv::rectangle(scene, cv::Rect(20, 30, 60, 40), cv::Scalar(255, 255, 255), cv::FILLED);
    cv::line(scene, cv::Point(0, 0), cv::Point(319, 239), cv::Scalar(0, 0, 0), 6);
    return scene;
}

// Attend qu'une condition soit vraie (ou que le delai soit ecoule)
template <typename F>
bool attendre(F condition, int timeoutMs) {
    auto debut = std::chrono::steady_clock::now();
    while (!condition()) {
        auto ecoule = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - debut).count();
        if (ecoule > timeoutMs) return false;
        Sleep(5);
    }
    return true;
}

struct Notifications {
    std::mutex m;
    std::vector<int> valeurs;
    void ajouter(int v) { std::lock_guard<std::mutex> l(m); valeurs.push_back(v); }
    std::vector<int> copie() { std::lock_guard<std::mutex> l(m); return valeurs; }
    size_t taille() { std::lock_guard<std::mutex> l(m); return valeurs.size(); }
};

DetectionConfig config(int intervalleMs, int cooldownMs, int pas) {
    DetectionConfig c;
    c.threshold = 0.9;
    c.scanIntervalMs = intervalleMs;
    c.cooldownMs = cooldownMs;
    c.counterStep = pas;
    return c;
}

} // namespace

TEST(scan_detecte_le_motif_et_incremente_le_compteur) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 1));
    d.setFrameSource([] { return sceneAvecMotif(); });

    Notifications n;
    d.setDetectionCallback([&](const DetectionResult&, int compteur) { n.ajouter(compteur); });

    d.startScanning();
    CHECK(attendre([&] { return n.taille() >= 3; }, 3000));
    d.stopScanning();

    auto valeurs = n.copie();
    CHECK(valeurs.size() >= 3);
    for (size_t i = 0; i < valeurs.size(); ++i) CHECK_EQ(valeurs[i], (int)i + 1);   // 1, 2, 3...
    CHECK_EQ(d.getCounter(), (int)valeurs.size());
}

TEST(scan_sans_motif_ne_compte_rien) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 1));
    d.setFrameSource([] { return sceneSansMotif(); });

    std::atomic<int> notifications{0};
    d.setDetectionCallback([&](const DetectionResult&, int) { notifications++; });

    d.startScanning();
    Sleep(300);
    d.stopScanning();

    CHECK_EQ(d.getCounter(), 0);
    CHECK_EQ(notifications.load(), 0);
    CHECK_LT(d.getLastConfidence(), 0.9);   // le score est quand meme mis a jour
}

TEST(scan_le_cooldown_limite_les_increments_du_compteur) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 60000, 1));      // 60 s : une seule detection possible
    d.setFrameSource([] { return sceneAvecMotif(); });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 1; }, 3000));
    Sleep(400);                             // ~20 scans supplementaires
    d.stopScanning();

    CHECK_EQ(d.getCounter(), 1);
}

TEST(scan_premiere_detection_n_est_pas_retardee_par_le_cooldown) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 300000, 1));     // cooldown maximal
    d.setFrameSource([] { return sceneAvecMotif(); });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 1; }, 1000));
    d.stopScanning();
    CHECK_EQ(d.getCounter(), 1);
}

TEST(scan_cooldown_court_permet_plusieurs_detections) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(10, 100, 1));
    d.setFrameSource([] { return sceneAvecMotif(); });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 3; }, 3000));
    d.stopScanning();

    // 3 detections espacees d'au moins 100 ms : pas plus d'une dizaine en ~1 s
    CHECK_GT(d.getCounter(), 2);
}

TEST(scan_pas_positif_du_compteur) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 5));
    d.setFrameSource([] { return sceneAvecMotif(); });

    Notifications n;
    d.setDetectionCallback([&](const DetectionResult&, int compteur) { n.ajouter(compteur); });

    d.startScanning();
    CHECK(attendre([&] { return n.taille() >= 3; }, 3000));
    d.stopScanning();

    auto valeurs = n.copie();
    for (size_t i = 0; i < valeurs.size(); ++i) CHECK_EQ(valeurs[i], 5 * ((int)i + 1));
}

TEST(scan_pas_negatif_du_compteur_descend_sous_zero) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, -2));
    d.setCounter(3);
    d.setFrameSource([] { return sceneAvecMotif(); });

    Notifications n;
    d.setDetectionCallback([&](const DetectionResult&, int compteur) { n.ajouter(compteur); });

    d.startScanning();
    CHECK(attendre([&] { return n.taille() >= 4; }, 3000));
    d.stopScanning();

    auto valeurs = n.copie();
    CHECK(valeurs.size() >= 4);
    CHECK_EQ(valeurs[0], 1);
    CHECK_EQ(valeurs[1], -1);
    CHECK_EQ(valeurs[2], -3);
    CHECK_EQ(valeurs[3], -5);
}

TEST(scan_compteur_modifie_a_la_main_pendant_le_scan_est_conserve) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 300, 1));
    d.setFrameSource([] { return sceneAvecMotif(); });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 1; }, 3000));
    d.setCounter(1000);                     // l'utilisateur edite le compteur
    CHECK(attendre([&] { return d.getCounter() >= 1001; }, 3000));
    d.stopScanning();

    CHECK_GT(d.getCounter(), 1000);         // on repart de 1000, pas de l'ancienne valeur
}

TEST(scan_les_reglages_modifies_pendant_le_scan_sont_pris_en_compte) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 1));
    d.setFrameSource([] { return sceneAvecMotif(); });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 2; }, 3000));

    // Seuil impossible : plus aucune detection
    DetectionConfig stricte = config(20, 0, 1);
    stricte.threshold = 2.0;
    d.setConfig(stricte);
    Sleep(150);                             // laisse finir le tour en cours
    int avant = d.getCounter();
    Sleep(300);
    int apres = d.getCounter();
    d.stopScanning();

    CHECK_EQ(avant, apres);
}

TEST(scan_image_vide_puis_image_valide) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 1));

    std::atomic<int> appels{0};
    d.setFrameSource([&] {
        // 11 captures vides (au-dela du seuil de ralentissement), puis le motif
        return (appels++ < 11) ? cv::Mat() : sceneAvecMotif();
    });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 1; }, 5000));
    d.stopScanning();

    CHECK_GT(d.getCounter(), 0);
}

TEST(scan_fenetre_cible_absente_ne_plante_pas) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 1));          // pas de source factice, pas de fenetre cible

    d.startScanning();
    Sleep(200);
    d.stopScanning();

    CHECK_EQ(d.getCounter(), 0);
}

TEST(scan_s_arrete_vite_meme_avec_un_long_intervalle) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(5000, 0, 1));        // 5 s entre deux scans
    d.setFrameSource([] { return sceneSansMotif(); });

    d.startScanning();
    Sleep(100);

    auto debut = std::chrono::steady_clock::now();
    d.stopScanning();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - debut).count();

    CHECK(!d.isScanning());
    CHECK_LT(ms, 1000);                     // avant : jusqu'a 5 s d'attente
}

TEST(scan_redemarrage_apres_arret) {
    ImageDetector d;
    d.setReferenceFromMat(motif());
    d.setConfig(config(20, 0, 1));
    d.setFrameSource([] { return sceneAvecMotif(); });

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() >= 1; }, 3000));
    d.stopScanning();
    int apresArret = d.getCounter();

    d.startScanning();
    CHECK(attendre([&] { return d.getCounter() > apresArret; }, 3000));
    d.stopScanning();
    CHECK_GT(d.getCounter(), apresArret);
}

TEST(scan_delai_entre_deux_scans) {
    CHECK_EQ(Timing::scanDelayMs(0, 500), 500);
    CHECK_EQ(Timing::scanDelayMs(1, 500), 500);
    CHECK_EQ(Timing::scanDelayMs(9, 500), 500);
    CHECK_EQ(Timing::scanDelayMs(10, 500), Timing::kFailureBackoffMs);   // ralentit apres 10 echecs
    CHECK_EQ(Timing::scanDelayMs(50, 100), Timing::kFailureBackoffMs);
    CHECK_EQ(Timing::scanDelayMs(0, 0), 1);                              // jamais d'attente nulle
    CHECK_EQ(Timing::scanDelayMs(0, -20), 1);
}
