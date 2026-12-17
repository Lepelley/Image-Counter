#pragma once
// ============================================================================
// Regles du compteur : pas d'incrementation, ajout d'une detection, boutons
// + et -, saisie d'une valeur. Un seul endroit pour le thread de scan
// (ImageDetector), le raccourci clavier et les boutons (MainWindow), la saisie
// (SettingsDialog) et les tests.
// Le compteur peut etre negatif (on peut decrementer sous zero). Il reste entre
// INT_MIN et INT_MAX et ne deborde jamais : aux extremes il s'arrete.
// ============================================================================
#include <algorithm>
#include <climits>
#include <optional>
#include <string>

namespace Counting {

// Le pas est non nul, de -1000 a -1 (decremente a chaque detection) ou de 1 a 1000.
constexpr int kStepMin = 1;
constexpr int kStepMax = 1000;
constexpr int kStepDefault = 1;
constexpr int kCounterMax = INT_MAX;
constexpr int kCounterMin = INT_MIN;

inline bool isStepValid(long long step) {
    return step != 0 && step >= -kStepMax && step <= kStepMax;
}

// Ramene un pas saisi dans les bornes (le signe est conserve ; 0 devient le pas par defaut)
inline int clampStep(long long step) {
    if (step == 0) return kStepDefault;
    return static_cast<int>(std::max<long long>(-kStepMax, std::min<long long>(kStepMax, step)));
}

// Compteur apres une detection (ou un appui sur le raccourci) : ajoute le pas
// (negatif : retire), sans depasser INT_MIN ni INT_MAX. Un pas hors bornes est
// ramene dans les bornes.
inline int afterDetection(int counter, int step) {
    long long total = static_cast<long long>(counter) + clampStep(step);
    return static_cast<int>(std::max<long long>(kCounterMin, std::min<long long>(total, kCounterMax)));
}

// Texte affiche a cote du compteur : "(+5)" ou "(-5)"
inline std::wstring stepLabel(int step) {
    return std::wstring(step < 0 ? L"(-" : L"(+") + std::to_wstring(step < 0 ? -static_cast<long long>(step) : step) + L")";
}

// Bouton "+" : toujours +1, quel que soit le pas
inline int increment(int counter) {
    return afterDetection(counter, 1);
}

// Bouton "-" : -1, le compteur peut devenir negatif
inline int decrement(int counter) {
    return counter > kCounterMin ? counter - 1 : kCounterMin;
}

// Lecture d'une valeur saisie : entier relatif, espaces autour tolerees.
// std::nullopt si la saisie est vide, n'est pas un entier ou depasse un int :
// l'appelant garde alors le compteur actuel.
inline std::optional<int> parse(const std::wstring& text) {
    size_t begin = 0, end = text.size();
    while (begin < end && (text[begin] == L' ' || text[begin] == L'\t')) ++begin;
    while (end > begin && (text[end - 1] == L' ' || text[end - 1] == L'\t' ||
                           text[end - 1] == L'\r' || text[end - 1] == L'\n')) --end;
    if (begin == end) return std::nullopt;

    bool negative = false;
    if (text[begin] == L'-' || text[begin] == L'+') {
        negative = (text[begin] == L'-');
        ++begin;
    }
    if (begin == end) return std::nullopt;

    long long value = 0;
    for (size_t i = begin; i < end; ++i) {
        if (text[i] < L'0' || text[i] > L'9') return std::nullopt;
        value = value * 10 + (text[i] - L'0');
        if (value > 2147483648LL) return std::nullopt;
    }
    if (negative) value = -value;
    if (value < kCounterMin || value > kCounterMax) return std::nullopt;
    return static_cast<int>(value);
}

} // namespace Counting
