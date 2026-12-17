#pragma once
// ============================================================================
// Regles de temps de la detection : bornes de saisie, conversion secondes <->
// millisecondes, analyse de la saisie utilisateur et test du cooldown.
// Un seul endroit pour l'interface (SettingsDialog), le thread de scan
// (ImageDetector) et les tests.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <cmath>
#include <locale>
#include <optional>
#include <sstream>
#include <string>

namespace Timing {

// Bornes affichees dans les parametres (en secondes)
constexpr double kScanIntervalMinSec = 0.05;
constexpr double kScanIntervalMaxSec = 5.0;
constexpr double kCooldownMinSec = 0.0;
constexpr double kCooldownMaxSec = 300.0;

// L'utilisateur saisit des secondes decimales, on stocke des ms entieres.
// Arrondi au plus proche : 32.3 s -> 32300 ms (et non 32299 par troncature).
inline int secondsToMs(double seconds) {
    return static_cast<int>(std::lround(seconds * 1000.0));
}

inline double msToSeconds(int ms) {
    return ms / 1000.0;
}

inline bool isScanIntervalValid(double seconds) {
    return seconds >= kScanIntervalMinSec && seconds <= kScanIntervalMaxSec;
}

inline bool isCooldownValid(double seconds) {
    return seconds >= kCooldownMinSec && seconds <= kCooldownMaxSec;
}

// Analyse une saisie en secondes : "10", "0.5" ou "0,5" (virgule francaise).
// Retourne std::nullopt si le texte n'est pas un nombre complet et fini.
inline std::optional<double> parseSeconds(const std::wstring& text) {
    std::wstring s = text;
    std::replace(s.begin(), s.end(), L',', L'.');

    std::wistringstream in(s);
    in.imbue(std::locale::classic());

    double value = 0.0;
    if (!(in >> value)) return std::nullopt;

    // Rien d'autre que des espaces apres le nombre
    wchar_t c;
    while (in.get(c)) {
        if (!std::iswspace(c)) return std::nullopt;
    }
    if (!std::isfinite(value)) return std::nullopt;
    return value;
}

// Vrai si une nouvelle detection peut incrementer le compteur.
// Un cooldown de 0 (ou negatif) ne bloque jamais.
inline bool cooldownElapsed(ULONGLONG now, ULONGLONG lastDetection, int cooldownMs) {
    if (cooldownMs <= 0) return true;
    return now - lastDetection >= static_cast<ULONGLONG>(cooldownMs);
}

// Apres plusieurs echecs de suite (fenetre fermee, capture vide), le scan ralentit
// pour ne pas saturer le processeur ni le journal.
constexpr int kMaxConsecutiveFailures = 10;
constexpr int kFailureBackoffMs = 500;

// Attente avant le prochain scan : l'intervalle choisi, ou le ralentissement
// si les echecs se repetent.
inline int scanDelayMs(int consecutiveFailures, int scanIntervalMs) {
    if (consecutiveFailures >= kMaxConsecutiveFailures) return kFailureBackoffMs;
    return scanIntervalMs > 0 ? scanIntervalMs : 1;
}

} // namespace Timing
