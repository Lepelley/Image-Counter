#pragma once
// ============================================================================
// Noms des onglets. Le fichier du compteur d'un onglet porte son nom
// ("Compteur 2.txt") : deux onglets au meme nom partageraient donc le meme
// fichier et se recopieraient mutuellement leur valeur.
// ============================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <vector>

namespace TabNaming {

// Comparaison sans tenir compte de la casse, accents compris ("\u00c9t\u00e9" = "\u00e9t\u00e9"),
// comme le systeme de fichiers Windows. std::towlower ne convertit pas les
// majuscules accentuees dans la locale par defaut.
inline bool sameName(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), static_cast<int>(a.size()),
                                b.c_str(), static_cast<int>(b.size()), TRUE) == CSTR_EQUAL;
}

inline bool isTaken(const std::vector<std::wstring>& existing, const std::wstring& name) {
    for (const auto& other : existing) {
        if (sameName(other, name)) return true;
    }
    return false;
}

// Plus petit "Compteur N" (N >= 1) qui n'est pas deja utilise.
// Avant : le numero etait "nombre d'onglets + 1" ; apres la suppression d'un onglet
// du milieu, le nouvel onglet recevait le nom d'un onglet existant.
inline std::wstring nextName(const std::vector<std::wstring>& existing,
                             const std::wstring& prefix = L"Compteur") {
    for (int n = 1;; ++n) {
        std::wstring candidate = prefix + L" " + std::to_wstring(n);
        if (!isTaken(existing, candidate)) return candidate;
    }
}

} // namespace TabNaming
