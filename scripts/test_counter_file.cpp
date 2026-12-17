// ============================================================================
// Tests des fichiers compteur : ecriture, lecture et synchronisation entre
// plusieurs compteurs partageant le meme fichier.
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"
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

// Reproduit MainWindow::saveCounterToFile
void ecrireCompteur(const std::wstring& chemin, int valeur) {
    std::wofstream f(chemin);
    if (f.is_open()) {
        f << valeur;
        f.close();
    }
}

// Reproduit MainWindow::loadCounterFromFile
bool lireCompteur(const std::wstring& chemin, int& valeur) {
    std::wifstream f(chemin);
    if (!f.is_open()) return false;
    int v = 0;
    if (f >> v) {
        valeur = v;
        return true;
    }
    return false;
}

// Reproduit MainWindow::getFileWriteTime
FILETIME tempsEcriture(const std::wstring& chemin) {
    FILETIME ft = {};
    HANDLE h = CreateFileW(chemin.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        GetFileTime(h, nullptr, nullptr, &ft);
        CloseHandle(h);
    }
    return ft;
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

    ecrireCompteur(chemin, 123);

    int valeur = -1;
    CHECK(lireCompteur(chemin, valeur));
    CHECK_EQ(valeur, 123);

    supprimer(chemin);
}

TEST(lecture_d_un_fichier_inexistant_echoue_proprement) {
    auto chemin = cheminTemporaire(L"absent");
    supprimer(chemin);

    int valeur = 999;
    CHECK(!lireCompteur(chemin, valeur));
    CHECK_EQ(valeur, 999);   // valeur inchangee
}

TEST(fichier_corrompu_ne_casse_pas_le_compteur) {
    auto chemin = cheminTemporaire(L"corrompu");
    {
        std::wofstream f(chemin);
        f << L"pas un nombre";
    }

    int valeur = 42;
    CHECK(!lireCompteur(chemin, valeur));
    CHECK_EQ(valeur, 42);

    supprimer(chemin);
}

TEST(valeurs_negatives_et_grandes_valeurs) {
    auto chemin = cheminTemporaire(L"valeurs");

    const int cas[] = {0, -1, -12345, 1000000, 2147483647};
    for (int attendu : cas) {
        ecrireCompteur(chemin, attendu);
        int valeur = 0;
        CHECK(lireCompteur(chemin, valeur));
        CHECK_EQ(valeur, attendu);
    }

    supprimer(chemin);
}

// ---------------------------------------------------------------------------
// Detection de modification externe (base de la synchro entre compteurs)
// ---------------------------------------------------------------------------
TEST(le_temps_de_modification_change_apres_ecriture) {
    auto chemin = cheminTemporaire(L"filetime");
    supprimer(chemin);

    ecrireCompteur(chemin, 1);
    FILETIME t1 = tempsEcriture(chemin);

    Sleep(50);   // resolution du systeme de fichiers
    ecrireCompteur(chemin, 2);
    FILETIME t2 = tempsEcriture(chemin);

    CHECK(!memeTemps(t1, t2));
    CHECK(CompareFileTime(&t1, &t2) < 0);

    supprimer(chemin);
}

TEST(pas_de_rechargement_si_le_fichier_n_a_pas_change) {
    auto chemin = cheminTemporaire(L"stable");
    ecrireCompteur(chemin, 10);

    FILETIME memorise = tempsEcriture(chemin);
    Sleep(50);
    FILETIME actuel = tempsEcriture(chemin);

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
    ecrireCompteur(chemin, 0);
    FILETIME tempsA = tempsEcriture(chemin);
    FILETIME tempsB = tempsA;

    // Le compteur A fait +1 et ecrit dans le fichier
    compteurA.setCounter(compteurA.getCounter() + 1);
    Sleep(50);
    ecrireCompteur(chemin, compteurA.getCounter());
    tempsA = tempsEcriture(chemin);

    // Le compteur B detecte le changement lors de son tick de verification
    FILETIME actuel = tempsEcriture(chemin);
    CHECK(!memeTemps(tempsB, actuel));

    int valeur = 0;
    CHECK(lireCompteur(chemin, valeur));
    compteurB.setCounter(valeur);
    tempsB = actuel;

    CHECK_EQ(compteurB.getCounter(), 1);
    CHECK_EQ(compteurA.getCounter(), compteurB.getCounter());

    // Dans l'autre sens : B fait +5
    compteurB.setCounter(compteurB.getCounter() + 5);
    Sleep(50);
    ecrireCompteur(chemin, compteurB.getCounter());

    actuel = tempsEcriture(chemin);
    CHECK(!memeTemps(tempsA, actuel));
    CHECK(lireCompteur(chemin, valeur));
    compteurA.setCounter(valeur);

    CHECK_EQ(compteurA.getCounter(), 6);
    CHECK_EQ(compteurA.getCounter(), compteurB.getCounter());

    supprimer(chemin);
}

TEST(un_compteur_ne_recharge_pas_sa_propre_ecriture) {
    auto chemin = cheminTemporaire(L"propre_ecriture");
    supprimer(chemin);

    ImageDetector compteur;
    compteur.setCounter(7);
    ecrireCompteur(chemin, compteur.getCounter());

    // On memorise le temps juste apres notre ecriture (comme saveCounterToFile)
    FILETIME memorise = tempsEcriture(chemin);

    Sleep(50);
    FILETIME actuel = tempsEcriture(chemin);

    // Aucun changement detecte -> pas de rechargement parasite
    CHECK(memeTemps(memorise, actuel));
    CHECK_EQ(compteur.getCounter(), 7);

    supprimer(chemin);
}
