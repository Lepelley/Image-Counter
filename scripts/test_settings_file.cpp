// ============================================================================
// Tests des fichiers de reglages (module SettingsFile, le meme code que celui
// utilise par MainWindow pour sauvegarder et restaurer settings.ini / tab_N.ini).
// ============================================================================
#include "test_framework.h"
#include "SettingsFile.h"
#include "TextEncoding.h"
#include "ImageFile.h"
#include "TabNaming.h"
#include <fstream>
#include <iterator>
#include <string>

namespace {

std::wstring cheminTemporaire(const wchar_t* nom) {
    wchar_t dossier[MAX_PATH];
    GetTempPathW(MAX_PATH, dossier);
    return std::wstring(dossier) + L"imagecounter_test_" + nom + L".ini";
}

bool fichierExiste(const std::wstring& chemin) {
    return GetFileAttributesW(chemin.c_str()) != INVALID_FILE_ATTRIBUTES;
}

void supprimer(const std::wstring& chemin) {
    DeleteFileW(chemin.c_str());
}

// Ce que l'ancienne version ecrivait (wofstream + std::endl, un octet par caractere)
const char* kAncienOnglet =
    "[Tab]\r\n"
    "Name=Compteur 1\r\n"
    "TargetWindowTitle=Bloc-notes\r\n"
    "ReferenceImagePath=C:\\Users\\vincent\\Documents\\ImageCounter\\tab_0_ref.png\r\n"
    "\r\n"
    "[Detection]\r\n"
    "Threshold=0.85\r\n"
    "ScanIntervalMs=500\r\n"
    "CooldownMs=10000\r\n"
    "DetectMultiple=0\r\n"
    "CounterStep=1\r\n"
    "UseGrayscale=1\r\n"
    "MatchMethod=2\r\n"
    "\r\n"
    "[Region]\r\n"
    "UseFullWindow=0\r\n"
    "X=10\r\n"
    "Y=20\r\n"
    "Width=300\r\n"
    "Height=150\r\n"
    "\r\n"
    "[Sound]\r\n"
    "Enabled=1\r\n"
    "Index=2\r\n"
    "\r\n"
    "[Save]\r\n"
    "FilePath=C:\\Users\\vincent\\Documents\\ImageCounter\\Compteur 1.txt\r\n"
    "\r\n"
    "[Hotkey]\r\n"
    "VirtualKey=113\r\n"
    "Modifiers=2\r\n";

TabSettings parseOnglet(const std::wstring& texte) {
    return SettingsFile::parseTab(SettingsFile::parse(texte));
}

TabSettings ongletPersonnalise() {
    TabSettings s;
    s.name = L"Chasse";
    s.targetWindowTitle = L"Ma fen\u00eatre";
    s.referenceImagePath = L"C:\\ref\\tab_3_ref.png";
    s.config.threshold = 0.9;
    s.config.scanIntervalMs = 250;
    s.config.cooldownMs = 4500;
    s.config.detectMultiple = true;
    s.config.counterStep = 5;
    s.config.useGrayscale = true;
    s.config.matchMethod = 1;
    s.region.useFullWindow = false;
    s.region.x = 11;
    s.region.y = 22;
    s.region.width = 333;
    s.region.height = 444;
    s.soundEnabled = true;
    s.soundIndex = 1;
    s.saveFilePath = L"D:\\compteurs\\chasse.txt";
    s.hotkeyVirtualKey = 120;
    s.hotkeyModifiers = 6;
    return s;
}

void verifierOnglet(const TabSettings& lu, const TabSettings& attendu) {
    CHECK(lu.name == attendu.name);
    CHECK(lu.targetWindowTitle == attendu.targetWindowTitle);
    CHECK(lu.referenceImagePath == attendu.referenceImagePath);
    CHECK_NEAR(lu.config.threshold, attendu.config.threshold, 1e-9);
    CHECK_EQ(lu.config.scanIntervalMs, attendu.config.scanIntervalMs);
    CHECK_EQ(lu.config.cooldownMs, attendu.config.cooldownMs);
    CHECK_EQ(lu.config.detectMultiple, attendu.config.detectMultiple);
    CHECK_EQ(lu.config.counterStep, attendu.config.counterStep);
    CHECK_EQ(lu.config.useGrayscale, attendu.config.useGrayscale);
    CHECK_EQ(lu.config.matchMethod, attendu.config.matchMethod);
    CHECK_EQ(lu.region.useFullWindow, attendu.region.useFullWindow);
    CHECK_EQ(lu.region.x, attendu.region.x);
    CHECK_EQ(lu.region.y, attendu.region.y);
    CHECK_EQ(lu.region.width, attendu.region.width);
    CHECK_EQ(lu.region.height, attendu.region.height);
    CHECK_EQ(lu.soundEnabled, attendu.soundEnabled);
    CHECK_EQ(lu.soundIndex, attendu.soundIndex);
    CHECK(lu.saveFilePath == attendu.saveFilePath);
    CHECK_EQ((int)lu.hotkeyVirtualKey, (int)attendu.hotkeyVirtualKey);
    CHECK_EQ((int)lu.hotkeyModifiers, (int)attendu.hotkeyModifiers);
}

} // namespace

// ---------------------------------------------------------------------------
// Aller-retour et compatibilite avec les anciens fichiers
// ---------------------------------------------------------------------------
TEST(reglages_aller_retour_d_un_onglet) {
    TabSettings attendu = ongletPersonnalise();
    verifierOnglet(parseOnglet(SettingsFile::formatTab(attendu)), attendu);
}

TEST(reglages_aller_retour_des_reglages_generaux) {
    GeneralSettings g;
    g.tabCount = 4;
    g.currentTab = 2;
    g.theme = 2;
    g.language = 1;

    GeneralSettings lu = SettingsFile::parseGeneral(SettingsFile::parse(SettingsFile::formatGeneral(g)));
    CHECK_EQ(lu.tabCount, 4);
    CHECK_EQ(lu.currentTab, 2);
    CHECK_EQ(lu.theme, 2);
    CHECK_EQ(lu.language, 1);
}

TEST(reglages_ancien_fichier_d_onglet_est_relu) {
    TabSettings s = parseOnglet(TextEncoding::decodeFileContent(kAncienOnglet));

    CHECK(s.name == L"Compteur 1");
    CHECK(s.targetWindowTitle == L"Bloc-notes");
    CHECK(s.referenceImagePath == L"C:\\Users\\vincent\\Documents\\ImageCounter\\tab_0_ref.png");
    CHECK_NEAR(s.config.threshold, 0.85, 1e-9);
    CHECK_EQ(s.config.scanIntervalMs, 500);
    CHECK_EQ(s.config.cooldownMs, 10000);
    CHECK_EQ(s.config.detectMultiple, false);
    CHECK_EQ(s.config.counterStep, 1);
    CHECK_EQ(s.config.useGrayscale, true);
    CHECK_EQ(s.config.matchMethod, 2);
    CHECK_EQ(s.region.useFullWindow, false);
    CHECK_EQ(s.region.x, 10);
    CHECK_EQ(s.region.y, 20);
    CHECK_EQ(s.region.width, 300);
    CHECK_EQ(s.region.height, 150);
    CHECK_EQ(s.soundEnabled, true);
    CHECK_EQ(s.soundIndex, 2);
    CHECK(s.saveFilePath == L"C:\\Users\\vincent\\Documents\\ImageCounter\\Compteur 1.txt");
    CHECK_EQ((int)s.hotkeyVirtualKey, 113);
    CHECK_EQ((int)s.hotkeyModifiers, 2);
}

TEST(reglages_ancien_fichier_general_est_relu) {
    const char* ancien =
        "[General]\r\nTabCount=3\r\nCurrentTab=1\r\n\r\n"
        "[Appearance]\r\nTheme=1\r\nLanguage=1\r\n\r\n";
    GeneralSettings g = SettingsFile::parseGeneral(SettingsFile::parse(TextEncoding::decodeFileContent(ancien)));
    CHECK_EQ(g.tabCount, 3);
    CHECK_EQ(g.currentTab, 1);
    CHECK_EQ(g.theme, 1);
    CHECK_EQ(g.language, 1);
}

TEST(reglages_ancien_format_ansi_un_octet_par_caractere) {
    // Sans BOM : "Caf\xE9" etait ecrit avec l'octet 0xE9
    CHECK(TextEncoding::decodeFileContent("Name=Caf\xE9") == L"Name=Caf\u00e9");
    // Avec BOM : UTF-8
    CHECK(TextEncoding::decodeFileContent("\xEF\xBB\xBF" "Name=Caf\xC3\xA9") == L"Name=Caf\u00e9");
    CHECK(TextEncoding::decodeFileContent("").empty());
}

TEST(reglages_fins_de_ligne_crlf_et_lf_equivalentes) {
    std::wstring crlf = TextEncoding::decodeFileContent(kAncienOnglet);
    std::wstring lf;
    for (wchar_t c : crlf) if (c != L'\r') lf += c;

    verifierOnglet(parseOnglet(lf), parseOnglet(crlf));
}

// ---------------------------------------------------------------------------
// Fichiers abimes : aucune exception, valeurs par defaut
// ---------------------------------------------------------------------------

// Regression : std::stoi / std::stod levaient une exception sur une valeur vide
// ou illisible, ce qui faisait planter l'application au demarrage.
TEST(reglages_valeurs_illisibles_ne_plantent_pas) {
    const TabSettings defauts{};
    TabSettings s = parseOnglet(
        L"[Detection]\r\n"
        L"Threshold=\r\n"
        L"ScanIntervalMs=abc\r\n"
        L"CooldownMs=99999999999999999999\r\n"
        L"CounterStep=\r\n"
        L"MatchMethod=-\r\n"
        L"UseGrayscale=oui\r\n"
        L"[Region]\r\n"
        L"X=1.5\r\n"
        L"Width=12abc\r\n"
        L"[Hotkey]\r\n"
        L"VirtualKey=\r\n");

    CHECK_NEAR(s.config.threshold, defauts.config.threshold, 1e-9);
    CHECK_EQ(s.config.scanIntervalMs, defauts.config.scanIntervalMs);
    CHECK_EQ(s.config.cooldownMs, defauts.config.cooldownMs);
    CHECK_EQ(s.config.counterStep, defauts.config.counterStep);
    CHECK_EQ(s.config.matchMethod, defauts.config.matchMethod);
    CHECK_EQ(s.config.useGrayscale, defauts.config.useGrayscale);
    CHECK_EQ(s.region.x, defauts.region.x);
    CHECK_EQ(s.region.width, defauts.region.width);
    CHECK_EQ((int)s.hotkeyVirtualKey, 0);
}

TEST(reglages_fichier_vide_ou_sans_sections_donne_les_valeurs_par_defaut) {
    const TabSettings defauts{};
    verifierOnglet(parseOnglet(L""), defauts);
    verifierOnglet(parseOnglet(L"n'importe quoi\r\n\r\n===\r\n[\r\n]\r\n"), defauts);

    GeneralSettings g = SettingsFile::parseGeneral(SettingsFile::parse(L""));
    CHECK_EQ(g.tabCount, 0);
    CHECK_EQ(g.currentTab, 0);
}

TEST(reglages_valeurs_hors_bornes_sont_remplacees_par_les_valeurs_par_defaut) {
    const TabSettings defauts{};
    TabSettings s = parseOnglet(
        L"[Detection]\r\n"
        L"Threshold=5\r\n"
        L"ScanIntervalMs=0\r\n"
        L"CooldownMs=-5\r\n"
        L"CounterStep=0\r\n"
        L"MatchMethod=7\r\n"
        L"[Region]\r\n"
        L"X=-3\r\n"
        L"Height=-10\r\n"
        L"[Sound]\r\n"
        L"Index=9\r\n"
        L"[Hotkey]\r\n"
        L"Modifiers=-1\r\n");

    CHECK_NEAR(s.config.threshold, defauts.config.threshold, 1e-9);
    CHECK_EQ(s.config.scanIntervalMs, defauts.config.scanIntervalMs);   // 0 ferait tourner le scan sans pause
    CHECK_EQ(s.config.cooldownMs, defauts.config.cooldownMs);
    CHECK_EQ(s.config.counterStep, 1);                  // 0 est refuse
    CHECK_EQ(s.config.matchMethod, 0);
    CHECK_EQ(s.region.x, 0);
    CHECK_EQ(s.region.height, 0);
    CHECK_EQ(s.soundIndex, 0);
    CHECK_EQ((int)s.hotkeyModifiers, 0);
}

TEST(reglages_valeurs_aux_limites_sont_conservees) {
    TabSettings s = parseOnglet(
        L"[Detection]\r\n"
        L"Threshold=1\r\n"
        L"ScanIntervalMs=50\r\n"
        L"CooldownMs=0\r\n"
        L"CounterStep=1000\r\n"
        L"MatchMethod=2\r\n");

    CHECK_NEAR(s.config.threshold, 1.0, 1e-9);
    CHECK_EQ(s.config.scanIntervalMs, 50);
    CHECK_EQ(s.config.cooldownMs, 0);        // cooldown nul autorise
    CHECK_EQ(s.config.counterStep, 1000);
    CHECK_EQ(s.config.matchMethod, 2);

    s = parseOnglet(L"[Detection]\r\nScanIntervalMs=5000\r\nCooldownMs=300000\r\nThreshold=0\r\n");
    CHECK_EQ(s.config.scanIntervalMs, 5000);
    CHECK_EQ(s.config.cooldownMs, 300000);
    CHECK_NEAR(s.config.threshold, 0.0, 1e-9);
}

TEST(reglages_pas_negatif_est_conserve) {
    CHECK_EQ(parseOnglet(L"[Detection]\r\nCounterStep=-1\r\n").config.counterStep, -1);
    CHECK_EQ(parseOnglet(L"[Detection]\r\nCounterStep=-1000\r\n").config.counterStep, -1000);
    CHECK_EQ(parseOnglet(L"[Detection]\r\nCounterStep=-1001\r\n").config.counterStep, 1);
    CHECK_EQ(parseOnglet(L"[Detection]\r\nCounterStep=0\r\n").config.counterStep, 1);

    TabSettings s;
    s.config.counterStep = -5;
    CHECK_EQ(parseOnglet(SettingsFile::formatTab(s)).config.counterStep, -5);
}

TEST(reglages_seuil_avec_virgule_decimale) {
    TabSettings s = parseOnglet(L"[Detection]\r\nThreshold=0,75\r\n");
    CHECK_NEAR(s.config.threshold, 0.75, 1e-9);
}

TEST(reglages_nombre_d_onglets_theme_et_langue_sont_bornes) {
    GeneralSettings g = SettingsFile::parseGeneral(SettingsFile::parse(
        L"[General]\r\nTabCount=999999\r\nCurrentTab=-4\r\n[Appearance]\r\nTheme=8\r\nLanguage=-1\r\n"));
    CHECK_EQ(g.tabCount, SettingsFile::kMaxTabs);   // evite une boucle de creation sans fin
    CHECK_EQ(g.currentTab, 0);
    CHECK_EQ(g.theme, 0);
    CHECK_EQ(g.language, 0);

    g = SettingsFile::parseGeneral(SettingsFile::parse(L"[General]\r\nTabCount=-3\r\n"));
    CHECK_EQ(g.tabCount, 0);
}

TEST(reglages_nom_d_onglet_vide_revient_au_nom_par_defaut) {
    CHECK(parseOnglet(L"[Tab]\r\nName=\r\n").name == L"Compteur");
    CHECK(parseOnglet(L"[Tab]\r\nName=   \r\n").name == L"Compteur");
}

// ---------------------------------------------------------------------------
// Texte
// ---------------------------------------------------------------------------

// Regression : un espace en fin de valeur etait supprime, et la fenetre cible
// n'etait plus retrouvee apres un redemarrage.
TEST(reglages_espaces_de_fin_sont_conserves) {
    TabSettings s;
    s.name = L"Boss ";
    s.targetWindowTitle = L"Fenetre avec espace ";
    TabSettings lu = parseOnglet(SettingsFile::formatTab(s));
    CHECK(lu.name == L"Boss ");
    CHECK(lu.targetWindowTitle == L"Fenetre avec espace ");
}

TEST(reglages_signe_egal_dans_une_valeur) {
    TabSettings s;
    s.name = L"a=b=c";
    s.targetWindowTitle = L"x = y";
    TabSettings lu = parseOnglet(SettingsFile::formatTab(s));
    CHECK(lu.name == L"a=b=c");
    CHECK(lu.targetWindowTitle == L"x = y");
}

TEST(reglages_derniere_valeur_d_une_cle_l_emporte) {
    TabSettings s = parseOnglet(L"[Detection]\r\nCounterStep=2\r\nCounterStep=7\r\n");
    CHECK_EQ(s.config.counterStep, 7);
}

// ---------------------------------------------------------------------------
// Fichiers sur disque
// ---------------------------------------------------------------------------

// Regression : avec un wofstream, un caractere hors du jeu de caracteres local
// (tiret long, apostrophe courbe, emoji) dans le titre de la fenetre faisait
// echouer l'ecriture : le seuil, le cooldown, la zone, le son, le fichier de
// sauvegarde et le raccourci n'etaient jamais ecrits.
TEST(reglages_caracteres_speciaux_ne_font_pas_perdre_le_reste_du_fichier) {
    auto chemin = cheminTemporaire(L"special");
    supprimer(chemin);

    TabSettings attendu = ongletPersonnalise();
    attendu.name = L"Chasse \u00e9t\u00e9 \u2728";
    attendu.targetWindowTitle = L"Document \u2014 Word \u2019 \xD83D\xDE00";

    CHECK(SettingsFile::writeFile(chemin, SettingsFile::formatTab(attendu)));

    auto texte = SettingsFile::readFile(chemin);
    CHECK(texte.has_value());
    verifierOnglet(parseOnglet(texte.value_or(L"")), attendu);

    supprimer(chemin);
}

TEST(reglages_fichier_ecrit_en_utf8_avec_bom) {
    auto chemin = cheminTemporaire(L"bom");
    supprimer(chemin);

    CHECK(SettingsFile::writeFile(chemin, L"Name=\u00e9"));

    std::ifstream f(chemin, std::ios::binary);
    std::string octets((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    CHECK(octets == "\xEF\xBB\xBF" "Name=\xC3\xA9");

    supprimer(chemin);
}

TEST(reglages_ecriture_remplace_le_fichier_sans_laisser_de_temporaire) {
    auto chemin = cheminTemporaire(L"atomique");
    supprimer(chemin);

    CHECK(SettingsFile::writeFile(chemin, L"Name=premier"));
    CHECK(SettingsFile::writeFile(chemin, L"Name=second"));

    auto texte = SettingsFile::readFile(chemin);
    CHECK(texte.has_value());
    CHECK(texte.value_or(L"") == L"Name=second");
    CHECK(!fichierExiste(chemin + L".tmp"));

    supprimer(chemin);
}

TEST(reglages_lecture_d_un_fichier_absent) {
    auto chemin = cheminTemporaire(L"absent");
    supprimer(chemin);
    CHECK(!SettingsFile::readFile(chemin).has_value());
}

TEST(reglages_ecriture_dans_un_dossier_inexistant_echoue) {
    CHECK(!SettingsFile::writeFile(L"C:\\dossier\\qui\\n_existe\\pas\\settings.ini", L"x"));
}

TEST(reglages_fichier_d_onglet_complet_sur_disque) {
    auto chemin = cheminTemporaire(L"onglet");
    supprimer(chemin);

    TabSettings attendu = ongletPersonnalise();
    CHECK(SettingsFile::writeFile(chemin, SettingsFile::formatTab(attendu)));

    auto texte = SettingsFile::readFile(chemin);
    CHECK(texte.has_value());
    verifierOnglet(parseOnglet(texte.value_or(L"")), attendu);

    supprimer(chemin);
}

// ---------------------------------------------------------------------------
// Image de reference dans un dossier au nom accentue (ex. un profil Windows avec un e accent).
// MainWindow l enregistre et ImageDetector la relit via ImageFile (chemin large),
// car cv::imread et cv::imwrite echouent sur un chemin accentue.
// ---------------------------------------------------------------------------
TEST(reglages_image_de_reference_dans_un_dossier_accentue) {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    std::wstring dossier = std::wstring(temp) + L"imagecounter_test_G\u00e9rard_\u00e9t\u00e9";
    CreateDirectoryW(dossier.c_str(), nullptr);
    std::wstring chemin = dossier + L"\\tab_0_ref.png";
    DeleteFileW(chemin.c_str());

    cv::Mat image(20, 30, CV_8UC3, cv::Scalar(10, 120, 200));

    CHECK(ImageFile::write(chemin, image));
    CHECK(fichierExiste(chemin));

    ImageDetector detecteur;
    CHECK(detecteur.loadReferenceImage(chemin));
    cv::Mat relue = ImageFile::read(chemin);
    CHECK_EQ(relue.cols, 30);
    CHECK_EQ(relue.rows, 20);

    DeleteFileW(chemin.c_str());
    RemoveDirectoryW(dossier.c_str());
}

// ---------------------------------------------------------------------------
// Noms et fichiers des onglets
// ---------------------------------------------------------------------------

// Regression : le nouvel onglet s'appelait "Compteur <nombre d'onglets + 1>". Apres la
// suppression d'un onglet du milieu, il prenait le nom d'un onglet existant et
// les deux partageaient le meme fichier de compteur.
TEST(reglages_nom_d_un_nouvel_onglet_est_toujours_libre) {
    using TabNaming::nextName;
    CHECK(nextName({}) == L"Compteur 1");
    CHECK(nextName({L"Compteur 1"}) == L"Compteur 2");
    CHECK(nextName({L"Compteur 1", L"Compteur 2"}) == L"Compteur 3");
    // "Compteur 2" supprime : 3 onglets restants, mais le numero 3 est deja pris
    CHECK(nextName({L"Compteur 1", L"Compteur 3"}) == L"Compteur 2");
    CHECK(nextName({L"Compteur 2", L"Compteur 3"}) == L"Compteur 1");
    // Onglets renommes
    CHECK(nextName({L"Boss", L"Compteur 2"}) == L"Compteur 1");
    CHECK(nextName({L"Boss", L"Chasse"}) == L"Compteur 1");
}

TEST(reglages_noms_d_onglets_compares_sans_tenir_compte_de_la_casse) {
    CHECK(TabNaming::sameName(L"Compteur 1", L"compteur 1"));
    CHECK(TabNaming::sameName(L"\u00c9t\u00e9", L"\u00e9t\u00e9"));
    CHECK(!TabNaming::sameName(L"Compteur 1", L"Compteur 2"));
    CHECK(!TabNaming::sameName(L"Compteur", L"Compteur "));
    CHECK(TabNaming::nextName({L"compteur 1"}) == L"Compteur 2");   // Compteur 1.txt serait le meme fichier
}

TEST(reglages_chemins_des_fichiers_d_onglet) {
    CHECK(SettingsFile::tabFilePath(L"C:\\x\\", 3) == L"C:\\x\\tab_3.ini");
    CHECK(SettingsFile::tabImagePath(L"C:\\x\\", 12) == L"C:\\x\\tab_12_ref.png");
}

TEST(reglages_fichiers_des_onglets_supprimes_sont_retires) {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    std::wstring dossier = std::wstring(temp) + L"imagecounter_test_onglets\\";
    CreateDirectoryW(dossier.c_str(), nullptr);

    for (int i = 0; i < 4; ++i) {
        CHECK(SettingsFile::writeFile(SettingsFile::tabFilePath(dossier, i), L"Name=x"));
        std::ofstream(SettingsFile::tabImagePath(dossier, i), std::ios::binary) << "png";
    }

    // Onglets 2 et 3 supprimes : leurs deux fichiers partent, ceux de 0 et 1 restent
    CHECK_EQ(SettingsFile::removeTabFiles(dossier, 2, 4), 4);
    CHECK(fichierExiste(SettingsFile::tabFilePath(dossier, 0)));
    CHECK(fichierExiste(SettingsFile::tabImagePath(dossier, 1)));
    CHECK(!fichierExiste(SettingsFile::tabFilePath(dossier, 2)));
    CHECK(!fichierExiste(SettingsFile::tabImagePath(dossier, 3)));

    // Deja supprimes, intervalle vide ou negatif : rien a faire, pas d'erreur
    CHECK_EQ(SettingsFile::removeTabFiles(dossier, 2, 4), 0);
    CHECK_EQ(SettingsFile::removeTabFiles(dossier, 3, 3), 0);
    CHECK_EQ(SettingsFile::removeTabFiles(dossier, 5, 2), 0);
    CHECK(fichierExiste(SettingsFile::tabFilePath(dossier, 1)));

    SettingsFile::removeTabFiles(dossier, 0, 4);
    RemoveDirectoryW(dossier.c_str());
}
