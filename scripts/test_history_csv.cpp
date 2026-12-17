// ============================================================================
// Tests de l'export CSV de l'historique (module HistoryCsv, le meme code que
// celui utilise par MainWindow::exportHistoryToCSV).
// ============================================================================
#include "test_framework.h"
#include "HistoryCsv.h"
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

DetectionEntry entree(int compteur, double confiance, const std::wstring& titre) {
    DetectionEntry e = {};
    e.timestamp.wYear = 2026;
    e.timestamp.wMonth = 1;
    e.timestamp.wDay = 2;
    e.timestamp.wHour = 3;
    e.timestamp.wMinute = 4;
    e.timestamp.wSecond = 5;
    e.counterValue = compteur;
    e.confidence = confiance;
    e.windowTitle = titre;
    return e;
}

// Decoupe une ligne CSV (separateur ';', champs entre guillemets possibles)
std::vector<std::wstring> decouper(const std::wstring& ligne) {
    std::vector<std::wstring> champs;
    std::wstring courant;
    bool entreGuillemets = false;

    for (size_t i = 0; i < ligne.size(); ++i) {
        wchar_t c = ligne[i];
        if (entreGuillemets) {
            if (c == L'"' && i + 1 < ligne.size() && ligne[i + 1] == L'"') {
                courant += L'"';
                ++i;
            } else if (c == L'"') {
                entreGuillemets = false;
            } else {
                courant += c;
            }
        } else if (c == L'"') {
            entreGuillemets = true;
        } else if (c == L';') {
            champs.push_back(courant);
            courant.clear();
        } else {
            courant += c;
        }
    }
    champs.push_back(courant);
    return champs;
}

std::wstring cheminTemporaire(const wchar_t* nom) {
    wchar_t dossier[MAX_PATH];
    GetTempPathW(MAX_PATH, dossier);
    return std::wstring(dossier) + L"imagecounter_test_" + nom + L".csv";
}

std::string lireOctets(const std::wstring& chemin) {
    std::ifstream f(chemin, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

size_t compter(const std::string& texte, const std::string& motif) {
    size_t n = 0;
    for (size_t pos = texte.find(motif); pos != std::string::npos; pos = texte.find(motif, pos + motif.size())) {
        ++n;
    }
    return n;
}

} // namespace

// ---------------------------------------------------------------------------
// Echappement des champs
// ---------------------------------------------------------------------------
TEST(csv_champ_simple_reste_inchange) {
    CHECK(HistoryCsv::escapeField(L"Mon jeu") == L"Mon jeu");
    CHECK(HistoryCsv::escapeField(L"Fen\u00eatre") == L"Fen\u00eatre");
    CHECK(HistoryCsv::escapeField(L"").empty());
}

TEST(csv_champ_avec_point_virgule_est_entoure_de_guillemets) {
    CHECK(HistoryCsv::escapeField(L"a;b") == L"\"a;b\"");
}

TEST(csv_guillemets_du_champ_sont_doubles) {
    CHECK(HistoryCsv::escapeField(L"niveau \"2\"") == L"\"niveau \"\"2\"\"\"");
}

TEST(csv_champ_avec_saut_de_ligne_est_entoure_de_guillemets) {
    CHECK(HistoryCsv::escapeField(L"a\nb") == L"\"a\nb\"");
    CHECK(HistoryCsv::escapeField(L"a\r\nb") == L"\"a\r\nb\"");
}

// Injection de formule : Excel executerait un titre comme "=cmd|..." ou "-2+3".
TEST(csv_champ_commencant_par_un_operateur_est_neutralise) {
    CHECK(HistoryCsv::escapeField(L"=SUM(A1:A9)") == L"'=SUM(A1:A9)");
    CHECK(HistoryCsv::escapeField(L"+1") == L"'+1");
    CHECK(HistoryCsv::escapeField(L"-2+3") == L"'-2+3");
    CHECK(HistoryCsv::escapeField(L"@cmd") == L"'@cmd");
    CHECK(HistoryCsv::escapeField(L"\tvaleur") == L"'\tvaleur");
}

TEST(csv_operateur_au_milieu_du_champ_est_laisse_tel_quel) {
    CHECK(HistoryCsv::escapeField(L"a=b") == L"a=b");
    CHECK(HistoryCsv::escapeField(L"Jeu - niveau 2") == L"Jeu - niveau 2");
    CHECK(HistoryCsv::escapeField(L"mail@exemple.fr") == L"mail@exemple.fr");
}

TEST(csv_operateur_et_point_virgule_combines) {
    // Neutralise d'abord, puis entoure de guillemets
    CHECK(HistoryCsv::escapeField(L"=a;b") == L"\"'=a;b\"");

    auto champs = decouper(HistoryCsv::formatEntry(entree(1, 0.5, L"=HYPERLINK(\"x\";\"y\")")));
    CHECK(champs.size() == 5);
    if (champs.size() == 5) {
        CHECK(champs[4] == L"'=HYPERLINK(\"x\";\"y\")");
    }
}

// Regression : un titre contenant ';' decalait toutes les colonnes suivantes.
TEST(csv_titre_avec_point_virgule_ne_decale_pas_les_colonnes) {
    const std::wstring titres[] = {
        L"Mon jeu; niveau 2",
        L"Titre avec \"guillemets\"",
        L"a;b;c;d;e;f",
        L";",
    };
    for (const auto& titre : titres) {
        auto champs = decouper(HistoryCsv::formatEntry(entree(12, 0.857, titre)));
        CHECK(champs.size() == 5);
        if (champs.size() == 5) {
            CHECK(champs[4] == titre);
        }
    }
}

// ---------------------------------------------------------------------------
// Contenu d'une ligne et du fichier
// ---------------------------------------------------------------------------
TEST(csv_format_des_colonnes) {
    auto ligne = HistoryCsv::formatEntry(entree(12, 0.857, L"Titre"));
    CHECK(ligne == L"2026-01-02;03:04:05;12;85%;Titre");
}

TEST(csv_pourcentage_sans_erreur_de_flottant) {
    // Regression : (int)(0.29 * 100) donnait 28
    CHECK_EQ(HistoryCsv::confidencePercent(0.29), 29);
    CHECK_EQ(HistoryCsv::confidencePercent(0.58), 58);
    CHECK_EQ(HistoryCsv::confidencePercent(0.857), 85);   // tronque comme l'interface
    CHECK_EQ(HistoryCsv::confidencePercent(0.0), 0);
    CHECK_EQ(HistoryCsv::confidencePercent(1.0), 100);
    CHECK_EQ(HistoryCsv::confidencePercent(0.999), 99);

    for (int p = 0; p <= 100; ++p) {
        CHECK_EQ(HistoryCsv::confidencePercent(p / 100.0), p);
    }
}

TEST(csv_historique_vide_ne_contient_que_l_entete) {
    CHECK(HistoryCsv::build({}) == L"Date;Heure;Compteur;Confiance;Fen\u00eatre\r\n");
}

TEST(csv_lignes_terminees_par_crlf) {
    std::vector<DetectionEntry> historique = {entree(1, 0.9, L"A"), entree(2, 0.8, L"B")};
    std::string csv = HistoryCsv::toUtf8(HistoryCsv::build(historique));

    CHECK_EQ((int)compter(csv, "\r\n"), 3);   // en-tete + 2 lignes
    CHECK_EQ((int)compter(csv, "\n"), 3);     // aucun \n isole
}

TEST(csv_conversion_utf8) {
    CHECK(HistoryCsv::toUtf8(L"").empty());
    CHECK(HistoryCsv::toUtf8(L"abc") == "abc");
    CHECK(HistoryCsv::toUtf8(L"\u00e9") == "\xC3\xA9");
    CHECK(HistoryCsv::toUtf8(L"\u2014") == "\xE2\x80\x94");
    CHECK(HistoryCsv::toUtf8(L"\xD83D\xDE00") == "\xF0\x9F\x98\x80");   // emoji (paire de substitution)
}

// ---------------------------------------------------------------------------
// Ecriture du fichier
// ---------------------------------------------------------------------------

// Regression : avec un wofstream, un caractere hors du jeu de caracteres local
// (tiret long, apostrophe courbe, emoji) faisait echouer l'ecriture : le reste
// du fichier etait perdu.
TEST(csv_ecriture_utf8_avec_bom_et_caracteres_speciaux) {
    auto chemin = cheminTemporaire(L"utf8");
    DeleteFileW(chemin.c_str());

    std::vector<DetectionEntry> historique = {
        entree(1, 0.9, L"Fen\u00eatre \u2014 l\u2019\u00e9t\u00e9"),
        entree(2, 0.9, L"Emoji \xD83D\xDE00 fin"),
        entree(3, 0.9, L"derniere_ligne"),
    };
    CHECK(HistoryCsv::writeFile(chemin, historique));

    std::string octets = lireOctets(chemin);
    CHECK(octets.size() > 3);
    CHECK(octets.compare(0, 3, "\xEF\xBB\xBF") == 0);                 // BOM UTF-8
    CHECK(octets.find("\xE2\x80\x94") != std::string::npos);         // tiret long
    CHECK(octets.find("\xE2\x80\x99") != std::string::npos);         // apostrophe courbe
    CHECK(octets.find("\xF0\x9F\x98\x80") != std::string::npos);     // emoji
    CHECK(octets.find("derniere_ligne") != std::string::npos);       // rien de perdu apres
    CHECK_EQ((int)compter(octets, "\r\n"), 4);                       // en-tete + 3 lignes

    DeleteFileW(chemin.c_str());
}

TEST(csv_ecriture_dans_un_dossier_inexistant_echoue) {
    CHECK(!HistoryCsv::writeFile(L"C:\\dossier\\qui\\n_existe\\pas\\historique.csv", {}));
}
