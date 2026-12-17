#pragma once
// ============================================================================
// Fichiers de reglages (settings.ini et tab_N.ini) : lecture tolerante,
// validation des valeurs et ecriture sure. Aucune dependance a l'interface.
//
// Le format du fichier ne change pas (sections [Tab], [Detection]...). Les
// fichiers ecrits par les anciennes versions restent lisibles.
// ============================================================================

#include "ImageCounter.h"

#include <map>
#include <optional>
#include <string>

// Reglages generaux (settings.ini)
struct GeneralSettings {
    int tabCount = 0;
    int currentTab = 0;
    int theme = 0;       // ThemeMode : 0 systeme, 1 clair, 2 sombre
    int language = 0;    // Language : 0 francais, 1 anglais
};

// Reglages d'un onglet (tab_N.ini)
struct TabSettings {
    std::wstring name = L"Compteur";
    std::wstring targetWindowTitle;
    std::wstring referenceImagePath;
    DetectionConfig config;
    CaptureRegion region;
    bool soundEnabled = false;
    int soundIndex = 0;
    std::wstring saveFilePath;
    UINT hotkeyVirtualKey = 0;
    UINT hotkeyModifiers = 0;
};

namespace SettingsFile {

constexpr int kMaxTabs = 100;

// Valeurs lues, indexees par "Section/Cle".
using Values = std::map<std::wstring, std::wstring>;

// Decoupe le texte en sections et en cles. Ne leve jamais d'exception : les
// lignes sans '=' sont ignorees, la derniere valeur d'une cle l'emporte, les
// espaces de fin des valeurs sont conserves (seuls \r et \n sont retires).
Values parse(const std::wstring& text);

// Construisent les reglages depuis les valeurs lues. Une valeur absente, non
// numerique ou hors des bornes de l'application est remplacee par la valeur
// par defaut.
GeneralSettings parseGeneral(const Values& values);
TabSettings parseTab(const Values& values);

// Texte du fichier (lignes terminees par CRLF).
std::wstring formatGeneral(const GeneralSettings& settings);
std::wstring formatTab(const TabSettings& settings);

// Fichiers d'un onglet. folder se termine par un antislash ("...\\ImageCounter\\").
std::wstring tabFilePath(const std::wstring& folder, int index);    // tab_N.ini
std::wstring tabImagePath(const std::wstring& folder, int index);   // tab_N_ref.png

// Supprime les fichiers des onglets numerotes de first (inclus) a last (exclu) :
// ceux d'onglets supprimes. Retourne le nombre de fichiers supprimes.
int removeTabFiles(const std::wstring& folder, int first, int last);

// Lit un fichier de reglages (UTF-8 avec BOM, ou ancien format sans BOM).
// std::nullopt si le fichier est absent ou illisible.
std::optional<std::wstring> readFile(const std::wstring& path);

// Ecrit le fichier en UTF-8 avec BOM, dans un fichier temporaire puis renomme :
// le fichier existant n'est jamais laisse vide ou a moitie ecrit.
bool writeFile(const std::wstring& path, const std::wstring& text);

} // namespace SettingsFile
