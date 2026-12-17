// ============================================================================
// Tests des fichiers compteur : ecriture, lecture et synchronisation entre
// plusieurs compteurs partageant le meme fichier.
//
// Ces tests utilisent directement le module CounterFile, le meme code que
// celui de l'application (MainWindow l'appelle pour sauvegarder, recharger et
// detecter les modifications externes).
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"
#include "CounterFile.h"
#include <climits>
#include <fstream>
#include <string>

namespace {

std::wstring cheminTemporaire(const wchar_t* nom) {
    wchar_t dossier[MAX_PATH];
    GetTempPathW(MAX_PATH, dossier);
    std::wstring chemin = dossier;
    chemin += L"imagecounter_test_";
    chemin += nom;
    chemin += L".txt";
    return chemin;
}

void ecrireTexte(const std::wstring& chemin, const wchar_t* texte) {
    std::wofstream f(chemin);
    f << texte;
}

bool memeTemps(const FILETIME& a, const FILETIME& b) {
    return CompareFileTime(&a, &b) == 0;
}

void supprimer(const std::wstring& chemin) {
    DeleteFileW(chemin.c_str());
}

} // namespace

TEST(ecriture_puis_lecture_du_compteur) {
    auto chemin = cheminTemporaire(L"basique");
    supprimer(chemin);

    CHECK(CounterFile::write(chemin, 123));

    auto valeur = CounterFile::read(chemin);
    CHECK(valeur.has_value());
    CHECK_EQ(valeur.value_or(-1), 123);

    supprimer(chemin);
}

TEST(ecriture_dans_un_dossier_inexistant_echoue) {
    CHECK(!CounterFile::write(L"C:\\dossier\\qui\\n_existe\\pas\\compteur.txt", 1));
}

TEST(lecture_d_un_fichier_inexistant_echoue_proprement) {
    auto chemin = cheminTemporaire(L"absent");
    supprimer(chemin);

    CHECK(!CounterFile::read(chemin).has_value());
}

TEST(fichier_corrompu_ne_casse_pas_le_compteur) {
    auto chemin = cheminTemporaire(L"corrompu");
    ecrireTexte(chemin, L"pas un nombre");

    // Pas de valeur : l'appelant garde son compteur actuel
    CHECK(!CounterFile::read(chemin).has_value());

    supprimer(chemin);
}

// Regression : un fichier vide (par exemple pendant qu'un autre compteur est
// en train de l'ecrire) etait lu comme 0 et remettait le compteur a zero.
TEST(fichier_vide_ne_remet_pas_le_compteur_a_zero) {
    auto chemin = cheminTemporaire(L"vide");
    ecrireTexte(chemin, L"");

    CHECK(!CounterFile::read(chemin).has_value());

    supprimer(chemin);
}

TEST(valeur_hors_limites_est_refusee) {
    auto chemin = cheminTemporaire(L"depassement");
    ecrireTexte(chemin, L"99999999999999999999");

    CHECK(!CounterFile::read(chemin).has_value());

    supprimer(chemin);
}

TEST(espaces_et_fin_de_ligne_sont_toleres) {
    auto chemin = cheminTemporaire(L"espaces");
    ecrireTexte(chemin, L"  42\r\n");

    auto valeur = CounterFile::read(chemin);
    CHECK(valeur.has_value());
    CHECK_EQ(valeur.value_or(-1), 42);

    supprimer(chemin);
}

TEST(valeurs_limites_du_compteur) {
    auto chemin = cheminTemporaire(L"valeurs");

    const int valides[] = {0, 1, 1000000, INT_MAX};
    for (int attendu : valides) {
        CHECK(CounterFile::write(chemin, attendu));
        auto valeur = CounterFile::read(chemin);
        CHECK(valeur.has_value());
        CHECK_EQ(valeur.value_or(-1), attendu);
    }

    // Le compteur de l'application n'est jamais negatif : une valeur negative
    // dans le fichier est ignoree.
    const int negatives[] = {-1, -12345, INT_MIN};
    for (int refusee : negatives) {
        CHECK(CounterFile::write(chemin, refusee));
        CHECK(!CounterFile::read(chemin).has_value());
    }

    supprimer(chemin);
}

// ---------------------------------------------------------------------------
// Nom de fichier derive du nom de l'onglet
// ---------------------------------------------------------------------------
TEST(nom_de_fichier_du_compteur_sans_caracteres_interdits) {
    CHECK(CounterFile::sanitizeFileName(L"Compteur 1") == L"Compteur 1");
    CHECK(CounterFile::sanitizeFileName(L"a\\b/c:d*e?f\"g<h>i|j") == L"a_b_c_d_e_f_g_h_i_j");
    CHECK(CounterFile::sanitizeFileName(L"Chasse \u00e9clair") == L"Chasse \u00e9clair");
    CHECK(CounterFile::sanitizeFileName(L"").empty());
}

// ---------------------------------------------------------------------------
// Detection de modification externe (base de la synchro entre compteurs)
// ---------------------------------------------------------------------------
TEST(le_temps_de_modification_change_apres_ecriture) {
    auto chemin = cheminTemporaire(L"filetime");
    supprimer(chemin);

    CounterFile::write(chemin, 1);
    FILETIME t1 = CounterFile::lastWriteTime(chemin);

    Sleep(50);   // resolution du systeme de fichiers
    CounterFile::write(chemin, 2);
    FILETIME t2 = CounterFile::lastWriteTime(chemin);

    CHECK(!memeTemps(t1, t2));
    CHECK(CompareFileTime(&t1, &t2) < 0);

    supprimer(chemin);
}

TEST(temps_de_modification_d_un_fichier_absent_est_nul) {
    auto chemin = cheminTemporaire(L"absent_filetime");
    supprimer(chemin);

    FILETIME ft = CounterFile::lastWriteTime(chemin);
    CHECK_EQ((int)ft.dwLowDateTime, 0);
    CHECK_EQ((int)ft.dwHighDateTime, 0);
}

TEST(pas_de_rechargement_si_le_fichier_n_a_pas_change) {
    auto chemin = cheminTemporaire(L"stable");
    CounterFile::write(chemin, 10);

    FILETIME memorise = CounterFile::lastWriteTime(chemin);
    Sleep(50);
    FILETIME actuel = CounterFile::lastWriteTime(chemin);

    // Aucune ecriture entre les deux -> aucune synchro ne doit se declencher
    CHECK(memeTemps(memorise, actuel));

    supprimer(chemin);
}

// ---------------------------------------------------------------------------
// Scenario complet : deux compteurs partagent le meme fichier.
// ---------------------------------------------------------------------------
TEST(synchronisation_entre_deux_compteurs_partageant_un_fichier) {
    auto chemin = cheminTemporaire(L"partage");
    supprimer(chemin);

    ImageDetector compteurA;
    ImageDetector compteurB;

    // Etat initial commun
    CounterFile::write(chemin, 0);
    FILETIME tempsA = CounterFile::lastWriteTime(chemin);
    FILETIME tempsB = tempsA;

    // Le compteur A fait +1 et ecrit dans le fichier
    compteurA.setCounter(compteurA.getCounter() + 1);
    Sleep(50);
    CounterFile::write(chemin, compteurA.getCounter());
    tempsA = CounterFile::lastWriteTime(chemin);

    // Le compteur B detecte le changement lors de son tick de verification
    FILETIME actuel = CounterFile::lastWriteTime(chemin);
    CHECK(!memeTemps(tempsB, actuel));

    auto valeur = CounterFile::read(chemin);
    CHECK(valeur.has_value());
    compteurB.setCounter(valeur.value_or(-1));
    tempsB = actuel;

    CHECK_EQ(compteurB.getCounter(), 1);
    CHECK_EQ(compteurA.getCounter(), compteurB.getCounter());

    // Dans l'autre sens : B fait +5
    compteurB.setCounter(compteurB.getCounter() + 5);
    Sleep(50);
    CounterFile::write(chemin, compteurB.getCounter());

    actuel = CounterFile::lastWriteTime(chemin);
    CHECK(!memeTemps(tempsA, actuel));
    valeur = CounterFile::read(chemin);
    CHECK(valeur.has_value());
    compteurA.setCounter(valeur.value_or(-1));

    CHECK_EQ(compteurA.getCounter(), 6);
    CHECK_EQ(compteurA.getCounter(), compteurB.getCounter());

    supprimer(chemin);
}

TEST(un_compteur_ne_recharge_pas_sa_propre_ecriture) {
    auto chemin = cheminTemporaire(L"propre_ecriture");
    supprimer(chemin);

    ImageDetector compteur;
    compteur.setCounter(7);
    CounterFile::write(chemin, compteur.getCounter());

    // On memorise le temps juste apres notre ecriture (comme saveCounterToFile)
    FILETIME memorise = CounterFile::lastWriteTime(chemin);

    Sleep(50);
    FILETIME actuel = CounterFile::lastWriteTime(chemin);

    // Aucun changement detecte -> pas de rechargement parasite
    CHECK(memeTemps(memorise, actuel));
    CHECK_EQ(compteur.getCounter(), 7);

    supprimer(chemin);
}
