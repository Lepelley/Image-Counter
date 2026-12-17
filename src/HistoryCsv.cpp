#include "HistoryCsv.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace HistoryCsv {

std::wstring escapeField(const std::wstring& rawField) {
    // Un champ qui commence par = + - @ (ou tabulation / retour chariot) serait
    // interprete comme une formule par Excel : on le neutralise avec une apostrophe.
    std::wstring field = rawField;
    if (!field.empty() && std::wstring(L"=+-@\t\r").find(field[0]) != std::wstring::npos) {
        field.insert(field.begin(), L'\'');
    }

    if (field.find_first_of(L";\"\r\n") == std::wstring::npos) {
        return field;
    }

    std::wstring escaped = L"\"";
    for (wchar_t c : field) {
        if (c == L'"') escaped += L'"';   // un guillemet s'ecrit ""
        escaped += c;
    }
    escaped += L'"';
    return escaped;
}

int confidencePercent(double confidence) {
    // Petite marge pour que 0.29 * 100 = 28.999999999999996 donne bien 29
    return static_cast<int>(std::floor(confidence * 100.0 + 1e-9));
}

std::wstring formatEntry(const DetectionEntry& entry) {
    const SYSTEMTIME& t = entry.timestamp;

    std::wostringstream line;
    line << std::setfill(L'0')
         << std::setw(4) << t.wYear << L'-'
         << std::setw(2) << t.wMonth << L'-'
         << std::setw(2) << t.wDay << L';'
         << std::setw(2) << t.wHour << L':'
         << std::setw(2) << t.wMinute << L':'
         << std::setw(2) << t.wSecond << L';'
         << std::setfill(L' ')
         << entry.counterValue << L';'
         << confidencePercent(entry.confidence) << L"%;"
         << escapeField(entry.windowTitle);
    return line.str();
}

std::wstring build(const std::vector<DetectionEntry>& history) {
    std::wstring csv = L"Date;Heure;Compteur;Confiance;Fen\u00eatre\r\n";
    for (const auto& entry : history) {
        csv += formatEntry(entry);
        csv += L"\r\n";
    }
    return csv;
}

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return std::string();

    int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                   nullptr, 0, nullptr, nullptr);
    if (size <= 0) return std::string();

    std::string utf8(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        &utf8[0], size, nullptr, nullptr);
    return utf8;
}

bool writeFile(const std::wstring& path, const std::vector<DetectionEntry>& history) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) return false;

    static const char bom[] = "\xEF\xBB\xBF";
    file.write(bom, 3);

    const std::string utf8 = toUtf8(build(history));
    file.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
    file.close();
    return !file.fail();
}

} // namespace HistoryCsv
