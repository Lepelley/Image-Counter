// ============================================================================
// Tests de capture de fenetre + NON-REGRESSION de la fuite de ressources GDI
// (bug du freeze apres ~15 minutes)
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"
#include <cstdint>
#include <cstdlib>

namespace {

bool guiTestsDesactives() {
    size_t len = 0;
    char buf[16] = {0};
    if (getenv_s(&len, buf, sizeof(buf), "IMAGECOUNTER_SKIP_GUI_TESTS") == 0 && len > 0) {
        return buf[0] == '1';
    }
    return false;
}

// Nombre d'objets GDI actuellement detenus par le processus
DWORD objetsGDI() {
    return GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
}

DWORD objetsUser() {
    return GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
}

// Cree une petite fenetre visible servant de cible de capture
class FenetreDeTest {
public:
    FenetreDeTest() {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = DefWindowProcW;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"ImageCounterTestWindow";
        wc.hbrBackground = CreateSolidBrush(RGB(30, 120, 200));
        m_brush = wc.hbrBackground;
        RegisterClassExW(&wc);

        m_hwnd = CreateWindowExW(
            0, L"ImageCounterTestWindow", L"Fenetre de test ImageCounter",
            WS_OVERLAPPEDWINDOW, 100, 100, 400, 300,
            nullptr, nullptr, wc.hInstance, nullptr);

        if (m_hwnd) {
            ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
            UpdateWindow(m_hwnd);
            pomper();
        }
    }

    ~FenetreDeTest() {
        if (m_hwnd) DestroyWindow(m_hwnd);
        UnregisterClassW(L"ImageCounterTestWindow", GetModuleHandleW(nullptr));
        if (m_brush) DeleteObject(m_brush);
    }

    void pomper() {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    HWND get() const { return m_hwnd; }

private:
    HWND m_hwnd = nullptr;
    HBRUSH m_brush = nullptr;
};

} // namespace

TEST(capture_sans_fenetre_cible_retourne_vide) {
    ImageDetector detector;
    CHECK(detector.getTargetWindow() == nullptr);
    CHECK(detector.captureWindow().empty());
    CHECK(detector.captureRegion().empty());
}

TEST(fenetre_cible_invalide_est_rejetee) {
    ImageDetector detector;
    HWND bidon = reinterpret_cast<HWND>(static_cast<uintptr_t>(0xDEADBEEF));
    CHECK(!detector.setTargetWindow(bidon));
}

TEST(enumeration_des_fenetres_retourne_des_resultats) {
    if (guiTestsDesactives()) SKIP("tests graphiques desactives");

    auto fenetres = ImageDetector::enumerateWindows();
    CHECK_GT(fenetres.size(), size_t(0));

    for (const auto& f : fenetres) {
        CHECK(f.first != nullptr);
        CHECK(IsWindow(f.first));
        CHECK(!f.second.empty());
    }
}

TEST(capture_d_une_fenetre_reelle_produit_une_image) {
    if (guiTestsDesactives()) SKIP("tests graphiques desactives");

    FenetreDeTest fenetre;
    if (!fenetre.get()) SKIP("impossible de creer une fenetre de test");

    ImageDetector detector;
    CHECK(detector.setTargetWindow(fenetre.get()));

    cv::Mat capture = detector.captureWindow();
    CHECK(!capture.empty());
    CHECK_GT(capture.cols, 0);
    CHECK_GT(capture.rows, 0);
    CHECK_EQ(capture.channels(), 3);
}

TEST(capture_d_une_zone_respecte_les_dimensions) {
    if (guiTestsDesactives()) SKIP("tests graphiques desactives");

    FenetreDeTest fenetre;
    if (!fenetre.get()) SKIP("impossible de creer une fenetre de test");

    ImageDetector detector;
    CHECK(detector.setTargetWindow(fenetre.get()));

    CaptureRegion region;
    region.useFullWindow = false;
    region.x = 10; region.y = 10;
    region.width = 100; region.height = 80;
    detector.setCaptureRegion(region);

    cv::Mat capture = detector.captureRegion();
    if (capture.empty()) SKIP("capture indisponible sur cet environnement");

    CHECK_EQ(capture.cols, 100);
    CHECK_EQ(capture.rows, 80);
}

// ---------------------------------------------------------------------------
// TEST CRITIQUE : non-regression de la fuite GDI qui provoquait le freeze
// apres ~15 minutes de scan (limite Windows ~10 000 objets par processus).
// ---------------------------------------------------------------------------
TEST(REGRESSION_pas_de_fuite_gdi_sur_captures_repetees) {
    if (guiTestsDesactives()) SKIP("tests graphiques desactives");

    FenetreDeTest fenetre;
    if (!fenetre.get()) SKIP("impossible de creer une fenetre de test");

    ImageDetector detector;
    CHECK(detector.setTargetWindow(fenetre.get()));

    // Chauffe : les premieres captures allouent des caches internes
    for (int i = 0; i < 20; ++i) {
        detector.captureWindow();
    }

    const DWORD gdiAvant = objetsGDI();
    const DWORD userAvant = objetsUser();

    const int kIterations = 500;
    for (int i = 0; i < kIterations; ++i) {
        cv::Mat m = detector.captureWindow();
        (void)m;
        if (i % 50 == 0) fenetre.pomper();
    }

    const DWORD gdiApres = objetsGDI();
    const DWORD userApres = objetsUser();

    const long croissanceGDI = static_cast<long>(gdiApres) - static_cast<long>(gdiAvant);
    const long croissanceUser = static_cast<long>(userApres) - static_cast<long>(userAvant);

    std::printf("      GDI : %lu -> %lu (%+ld) sur %d captures\n",
                gdiAvant, gdiApres, croissanceGDI, kIterations);
    std::printf("      USER: %lu -> %lu (%+ld)\n",
                userAvant, userApres, croissanceUser);

    // Avec la fuite, on gagnait ~1 objet par capture (500 ici).
    // Une implementation propre reste stable a quelques objets pres.
    CHECK_LT(croissanceGDI, 25L);
    CHECK_LT(croissanceUser, 25L);
}

// ---------------------------------------------------------------------------
// La fenetre cible disparait pendant le scan : ne doit ni crasher ni bloquer.
// ---------------------------------------------------------------------------
TEST(REGRESSION_fenetre_detruite_pendant_la_capture) {
    if (guiTestsDesactives()) SKIP("tests graphiques desactives");

    ImageDetector detector;
    HWND hwnd = nullptr;

    {
        FenetreDeTest fenetre;
        if (!fenetre.get()) SKIP("impossible de creer une fenetre de test");
        hwnd = fenetre.get();
        CHECK(detector.setTargetWindow(hwnd));
        CHECK(!detector.captureWindow().empty());
    } // la fenetre est detruite ici

    CHECK(!IsWindow(hwnd));

    // Doit retourner une image vide sans planter, meme repete
    for (int i = 0; i < 50; ++i) {
        cv::Mat m = detector.captureWindow();
        CHECK(m.empty());
    }
}

// ---------------------------------------------------------------------------
// Cycle demarrage/arret du thread de scan : pas de deadlock, pas de fuite.
// ---------------------------------------------------------------------------
TEST(REGRESSION_cycles_start_stop_du_scan) {
    ImageDetector detector;
    detector.setReferenceFromMat(cv::Mat(20, 20, CV_8UC3, cv::Scalar(7, 7, 7)));

    DetectionConfig cfg;
    cfg.scanIntervalMs = 50;
    detector.setConfig(cfg);

    const DWORD gdiAvant = objetsGDI();

    for (int i = 0; i < 10; ++i) {
        detector.startScanning();
        CHECK(detector.isScanning());
        Sleep(30);
        detector.stopScanning();
        CHECK(!detector.isScanning());
    }

    // Double appel : ne doit pas bloquer
    detector.stopScanning();
    detector.startScanning();
    detector.startScanning();
    detector.stopScanning();
    CHECK(!detector.isScanning());

    const long croissanceGDI = static_cast<long>(objetsGDI()) - static_cast<long>(gdiAvant);
    CHECK_LT(croissanceGDI, 25L);
}
