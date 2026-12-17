#include "SettingsFile.h"

#include "TextEncoding.h"
#include "Timing.h"
#include "Counting.h"

#include <algorithm>
#include <climits>
#include <cwctype>
#include <fstream>
#include <iterator>
#include <locale>
#include <sstream>

namespace SettingsFile {

namespace {

std::wstring trim(const std::wstring& s) {
    size_t begin = 0;
    size_t end = s.size();
    while (begin < end && std::iswspace(s[begin])) ++begin;
    while (end > begin && std::iswspace(s[end - 1])) --end;
    return s.substr(begin, end - begin);
}

const std::wstring* lookup(const Values& values, const wchar_t* key) {
    auto it = values.find(key);
    return it == values.end() ? nullptr : &it->second;
}

std::optional<int> parseInt(const std::wstring& raw) {
    std::wistringstream in(raw);
    in.imbue(std::locale::classic());

    long long value = 0;
    if (!(in >> value)) return std::nullopt;          // vide, texte, depassement

    wchar_t c;
    while (in.get(c)) {
        if (!std::iswspace(c)) return std::nullopt;   // "85abc"
    }
    if (value < INT_MIN || value > INT_MAX) return std::nullopt;
    return static_cast<int>(value);
}

// Entier lu, valide seulement dans [min, max]; sinon la valeur par defaut.
int intValue(const Values& values, const wchar_t* key, int defaultValue, int min, int max) {
    if (const std::wstring* raw = lookup(values, key)) {
        if (auto value = parseInt(*raw)) {
            if (*value >= min && *value <= max) return *value;
        }
    }
    return defaultValue;
}

bool boolValue(const Values& values, const wchar_t* key, bool defaultValue) {
    if (const std::wstring* raw = lookup(values, key)) {
        if (auto value = parseInt(*raw)) return *value != 0;
    }
    return defaultValue;
}

double thresholdValue(const Values& values, double defaultValue) {
    if (const std::wstring* raw = lookup(values, L"Detection/Threshold")) {
        // Meme lecture que la saisie : point ou virgule decimale
        if (auto value = Timing::parseSeconds(*raw)) {
            if (*value >= 0.0 && *value <= 1.0) return *value;
        }
    }
    return defaultValue;
}

std::wstring textValue(const Values& values, const wchar_t* key, const std::wstring& defaultValue) {
    if (const std::wstring* raw = lookup(values, key)) return *raw;
    return defaultValue;
}

std::wstring number(double value) {
    std::wostringstream out;
    out.imbue(std::locale::classic());
    out << value;
    return out.str();
}

} // namespace

Values parse(const std::wstring& text) {
    Values values;
    std::wstring section;

    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(L'\n', start);
        std::wstring line = text.substr(start, end == std::wstring::npos ? std::wstring::npos : end - start);
        start = (end == std::wstring::npos) ? text.size() + 1 : end + 1;

        if (!line.empty() && line.back() == L'\r') line.pop_back();

        std::wstring trimmed = trim(line);
        if (trimmed.empty()) continue;

        // [Section]
        if (trimmed.front() == L'[' && trimmed.back() == L']') {
            section = trim(trimmed.substr(1, trimmed.size() - 2));
            continue;
        }

        // Cle=Valeur (la valeur est conservee telle quelle, espaces compris)
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;

        std::wstring key = trim(line.substr(0, eq));
        if (key.empty()) continue;

        values[section + L"/" + key] = line.substr(eq + 1);
    }
    return values;
}

GeneralSettings parseGeneral(const Values& values) {
    GeneralSettings s;
    s.tabCount = intValue(values, L"General/TabCount", 0, 0, INT_MAX);
    if (s.tabCount > kMaxTabs) s.tabCount = kMaxTabs;
    s.currentTab = intValue(values, L"General/CurrentTab", 0, 0, INT_MAX);
    s.theme = intValue(values, L"Appearance/Theme", 0, 0, 2);
    s.language = intValue(values, L"Appearance/Language", 0, 0, 1);
    return s;
}

TabSettings parseTab(const Values& values) {
    TabSettings s;
    const DetectionConfig defaults{};

    s.name = textValue(values, L"Tab/Name", s.name);
    if (trim(s.name).empty()) s.name = L"Compteur";
    s.targetWindowTitle = textValue(values, L"Tab/TargetWindowTitle", L"");
    s.referenceImagePath = textValue(values, L"Tab/ReferenceImagePath", L"");

    s.config.threshold = thresholdValue(values, defaults.threshold);

    // Bornes de la fenetre des parametres : intervalle 0,05 a 5 s, cooldown 0 a 300 s
    s.config.scanIntervalMs = intValue(values, L"Detection/ScanIntervalMs", defaults.scanIntervalMs,
        Timing::secondsToMs(Timing::kScanIntervalMinSec), Timing::secondsToMs(Timing::kScanIntervalMaxSec));
    s.config.cooldownMs = intValue(values, L"Detection/CooldownMs", defaults.cooldownMs,
        Timing::secondsToMs(Timing::kCooldownMinSec), Timing::secondsToMs(Timing::kCooldownMaxSec));
    s.config.detectMultiple = boolValue(values, L"Detection/DetectMultiple", defaults.detectMultiple);
    s.config.counterStep = intValue(values, L"Detection/CounterStep", defaults.counterStep, -Counting::kStepMax, Counting::kStepMax);
    if (!Counting::isStepValid(s.config.counterStep)) s.config.counterStep = defaults.counterStep;   // 0 : pas par defaut
    s.config.useGrayscale = boolValue(values, L"Detection/UseGrayscale", defaults.useGrayscale);
    s.config.matchMethod = intValue(values, L"Detection/MatchMethod", defaults.matchMethod, 0, 2);

    s.region.useFullWindow = boolValue(values, L"Region/UseFullWindow", s.region.useFullWindow);
    s.region.x = intValue(values, L"Region/X", 0, 0, INT_MAX);
    s.region.y = intValue(values, L"Region/Y", 0, 0, INT_MAX);
    s.region.width = intValue(values, L"Region/Width", 0, 0, INT_MAX);
    s.region.height = intValue(values, L"Region/Height", 0, 0, INT_MAX);

    s.soundEnabled = boolValue(values, L"Sound/Enabled", false);
    s.soundIndex = intValue(values, L"Sound/Index", 0, 0, 2);

    s.saveFilePath = textValue(values, L"Save/FilePath", L"");

    s.hotkeyVirtualKey = static_cast<UINT>(intValue(values, L"Hotkey/VirtualKey", 0, 0, INT_MAX));
    s.hotkeyModifiers = static_cast<UINT>(intValue(values, L"Hotkey/Modifiers", 0, 0, INT_MAX));
    return s;
}

std::wstring formatGeneral(const GeneralSettings& s) {
    std::wostringstream out;
    out << L"[General]\r\n"
        << L"TabCount=" << s.tabCount << L"\r\n"
        << L"CurrentTab=" << s.currentTab << L"\r\n"
        << L"\r\n"
        << L"[Appearance]\r\n"
        << L"Theme=" << s.theme << L"\r\n"
        << L"Language=" << s.language << L"\r\n"
        << L"\r\n";
    return out.str();
}

std::wstring formatTab(const TabSettings& s) {
    std::wostringstream out;
    out << L"[Tab]\r\n"
        << L"Name=" << s.name << L"\r\n"
        << L"TargetWindowTitle=" << s.targetWindowTitle << L"\r\n"
        << L"ReferenceImagePath=" << s.referenceImagePath << L"\r\n"
        << L"\r\n"
        << L"[Detection]\r\n"
        << L"Threshold=" << number(s.config.threshold) << L"\r\n"
        << L"ScanIntervalMs=" << s.config.scanIntervalMs << L"\r\n"
        << L"CooldownMs=" << s.config.cooldownMs << L"\r\n"
        << L"DetectMultiple=" << (s.config.detectMultiple ? 1 : 0) << L"\r\n"
        << L"CounterStep=" << s.config.counterStep << L"\r\n"
        << L"UseGrayscale=" << (s.config.useGrayscale ? 1 : 0) << L"\r\n"
        << L"MatchMethod=" << s.config.matchMethod << L"\r\n"
        << L"\r\n"
        << L"[Region]\r\n"
        << L"UseFullWindow=" << (s.region.useFullWindow ? 1 : 0) << L"\r\n"
        << L"X=" << s.region.x << L"\r\n"
        << L"Y=" << s.region.y << L"\r\n"
        << L"Width=" << s.region.width << L"\r\n"
        << L"Height=" << s.region.height << L"\r\n"
        << L"\r\n"
        << L"[Sound]\r\n"
        << L"Enabled=" << (s.soundEnabled ? 1 : 0) << L"\r\n"
        << L"Index=" << s.soundIndex << L"\r\n"
        << L"\r\n"
        << L"[Save]\r\n"
        << L"FilePath=" << s.saveFilePath << L"\r\n"
        << L"\r\n"
        << L"[Hotkey]\r\n"
        << L"VirtualKey=" << s.hotkeyVirtualKey << L"\r\n"
        << L"Modifiers=" << s.hotkeyModifiers << L"\r\n";
    return out.str();
}

std::optional<std::wstring> readFile(const std::wstring& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return std::nullopt;

    std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return TextEncoding::decodeFileContent(bytes);
}

bool writeFile(const std::wstring& path, const std::wstring& text) {
    const std::wstring temp = path + L".tmp";

    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;

        const std::string bytes = TextEncoding::encodeFileContent(text);
        file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        file.close();
        if (file.fail()) {
            DeleteFileW(temp.c_str());
            return false;
        }
    }

    if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp.c_str());
        return false;
    }
    return true;
}

std::wstring tabFilePath(const std::wstring& folder, int index) {
    return folder + L"tab_" + std::to_wstring(index) + L".ini";
}

std::wstring tabImagePath(const std::wstring& folder, int index) {
    return folder + L"tab_" + std::to_wstring(index) + L"_ref.png";
}

int removeTabFiles(const std::wstring& folder, int first, int last) {
    int removed = 0;
    for (int i = std::max(first, 0); i < last; ++i) {
        if (DeleteFileW(tabFilePath(folder, i).c_str())) ++removed;
        if (DeleteFileW(tabImagePath(folder, i).c_str())) ++removed;
    }
    return removed;
}

} // namespace SettingsFile
