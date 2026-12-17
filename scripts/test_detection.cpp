// ============================================================================
// Tests du moteur de detection (template matching, seuil, compteur)
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"

namespace {

// Cree une image synthetique : fond gris + un motif colore a (x, y)
cv::Mat makeScene(int w, int h, int patternX, int patternY, int patternSize) {
    cv::Mat scene(h, w, CV_8UC3, cv::Scalar(90, 90, 90));
    cv::rectangle(scene,
                  cv::Rect(patternX, patternY, patternSize, patternSize),
                  cv::Scalar(20, 200, 40), cv::FILLED);
    cv::circle(scene,
               cv::Point(patternX + patternSize / 2, patternY + patternSize / 2),
               patternSize / 4, cv::Scalar(240, 30, 30), cv::FILLED);
    return scene;
}

cv::Mat cropPattern(const cv::Mat& scene, int x, int y, int size) {
    return scene(cv::Rect(x, y, size, size)).clone();
}

} // namespace

// --- Detection nominale -----------------------------------------------------

TEST(detection_trouve_le_motif_a_la_bonne_position) {
    cv::Mat scene = makeScene(640, 480, 200, 150, 48);
    cv::Mat ref = cropPattern(scene, 200, 150, 48);

    ImageDetector detector;
    detector.setReferenceFromMat(ref);

    DetectionConfig cfg;
    cfg.threshold = 0.9;
    detector.setConfig(cfg);

    DetectionResult r = detector.detectImage(scene);

    CHECK(r.found);
    CHECK_NEAR(r.confidence, 1.0, 0.02);
    CHECK_EQ(r.location.x, 200);
    CHECK_EQ(r.location.y, 150);
}

TEST(detection_echoue_si_motif_absent) {
    cv::Mat scene = makeScene(640, 480, 200, 150, 48);
    cv::Mat autre(48, 48, CV_8UC3, cv::Scalar(255, 255, 255));
    cv::line(autre, cv::Point(0, 0), cv::Point(47, 47), cv::Scalar(0, 0, 0), 5);

    ImageDetector detector;
    detector.setReferenceFromMat(autre);

    DetectionConfig cfg;
    cfg.threshold = 0.95;
    detector.setConfig(cfg);

    DetectionResult r = detector.detectImage(scene);
    CHECK(!r.found);
    CHECK_LT(r.confidence, 0.95);
}

TEST(seuil_influence_le_resultat) {
    cv::Mat scene = makeScene(400, 300, 100, 100, 40);
    cv::Mat ref = cropPattern(scene, 100, 100, 40);
    // On bruite legerement la reference pour ne pas avoir un match parfait
    cv::Mat bruit(ref.size(), ref.type());
    cv::randn(bruit, 0, 18);
    ref += bruit;

    ImageDetector detector;
    detector.setReferenceFromMat(ref);

    DetectionConfig bas;
    bas.threshold = 0.5;
    detector.setConfig(bas);
    CHECK(detector.detectImage(scene).found);

    DetectionConfig haut;
    haut.threshold = 0.999999;
    detector.setConfig(haut);
    CHECK(!detector.detectImage(scene).found);
}

// --- Cas limites (regressions anti-crash) -----------------------------------

TEST(source_vide_ne_crashe_pas) {
    ImageDetector detector;
    detector.setReferenceFromMat(cv::Mat(10, 10, CV_8UC3, cv::Scalar(1, 2, 3)));

    DetectionResult r = detector.detectImage(cv::Mat());
    CHECK(!r.found);
    CHECK_EQ(r.confidence, 0.0);
}

TEST(sans_image_de_reference_pas_de_detection) {
    ImageDetector detector;
    CHECK(!detector.hasReferenceImage());

    cv::Mat scene = makeScene(320, 240, 50, 50, 30);
    DetectionResult r = detector.detectImage(scene);
    CHECK(!r.found);
}

TEST(reference_plus_grande_que_la_source_ne_crashe_pas) {
    ImageDetector detector;
    detector.setReferenceFromMat(cv::Mat(200, 200, CV_8UC3, cv::Scalar(10, 10, 10)));

    cv::Mat petiteScene(50, 50, CV_8UC3, cv::Scalar(10, 10, 10));
    DetectionResult r = detector.detectImage(petiteScene);
    CHECK(!r.found);
}

TEST(clear_reference_remet_a_zero) {
    ImageDetector detector;
    detector.setReferenceFromMat(cv::Mat(20, 20, CV_8UC3, cv::Scalar(5, 5, 5)));
    CHECK(detector.hasReferenceImage());

    detector.clearReferenceImage();
    CHECK(!detector.hasReferenceImage());
    CHECK(detector.getReferenceImage().empty());
}

TEST(chargement_image_inexistante_retourne_false) {
    ImageDetector detector;
    CHECK(!detector.loadReferenceImage(L"C:\\chemin\\qui\\nexiste\\pas_12345.png"));
    CHECK(!detector.hasReferenceImage());
}

// --- Options de detection ---------------------------------------------------

TEST(mode_niveaux_de_gris_fonctionne) {
    cv::Mat scene = makeScene(500, 400, 120, 90, 60);
    cv::Mat ref = cropPattern(scene, 120, 90, 60);

    ImageDetector detector;
    detector.setReferenceFromMat(ref);

    DetectionConfig cfg;
    cfg.useGrayscale = true;
    cfg.threshold = 0.9;
    detector.setConfig(cfg);

    DetectionResult r = detector.detectImage(scene);
    CHECK(r.found);
    CHECK_EQ(r.location.x, 120);
    CHECK_EQ(r.location.y, 90);
}

TEST(les_trois_methodes_de_matching_trouvent_le_motif) {
    cv::Mat scene = makeScene(400, 400, 160, 200, 50);
    cv::Mat ref = cropPattern(scene, 160, 200, 50);

    for (int method = 0; method <= 2; ++method) {
        ImageDetector detector;
        detector.setReferenceFromMat(ref);

        DetectionConfig cfg;
        cfg.matchMethod = method;   // 0=CCOEFF, 1=CCORR, 2=SQDIFF
        cfg.threshold = 0.9;
        detector.setConfig(cfg);

        DetectionResult r = detector.detectImage(scene);
        CHECK(r.found);
        CHECK_EQ(r.location.x, 160);
        CHECK_EQ(r.location.y, 200);
    }
}

// --- Compteur ---------------------------------------------------------------

TEST(compteur_set_get_reset) {
    ImageDetector detector;
    CHECK_EQ(detector.getCounter(), 0);

    detector.setCounter(42);
    CHECK_EQ(detector.getCounter(), 42);

    detector.resetCounter();
    CHECK_EQ(detector.getCounter(), 0);

    detector.setCounter(-7);   // valeurs negatives autorisees
    CHECK_EQ(detector.getCounter(), -7);
}

// --- Configuration ----------------------------------------------------------

TEST(config_aller_retour) {
    ImageDetector detector;

    DetectionConfig cfg;
    cfg.threshold = 0.73;
    cfg.scanIntervalMs = 250;
    cfg.cooldownMs = 15000;
    cfg.counterStep = 5;
    cfg.useGrayscale = true;
    cfg.matchMethod = 2;
    detector.setConfig(cfg);

    DetectionConfig out = detector.getConfig();
    CHECK_NEAR(out.threshold, 0.73, 1e-9);
    CHECK_EQ(out.scanIntervalMs, 250);
    CHECK_EQ(out.cooldownMs, 15000);
    CHECK_EQ(out.counterStep, 5);
    CHECK_EQ(out.useGrayscale, true);
    CHECK_EQ(out.matchMethod, 2);
}

TEST(zone_de_capture_aller_retour) {
    ImageDetector detector;

    CaptureRegion region;
    region.x = 10; region.y = 20;
    region.width = 300; region.height = 200;
    region.useFullWindow = false;
    detector.setCaptureRegion(region);

    CaptureRegion out = detector.getCaptureRegion();
    CHECK_EQ(out.x, 10);
    CHECK_EQ(out.y, 20);
    CHECK_EQ(out.width, 300);
    CHECK_EQ(out.height, 200);
    CHECK_EQ(out.useFullWindow, false);
}
