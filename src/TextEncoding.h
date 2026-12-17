#pragma once
// ============================================================================
// Conversions de texte pour les fichiers : UTF-16 <-> UTF-8, et lecture des
// fichiers de l'application (UTF-8 avec BOM, ou ancien format sans BOM).
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>

namespace TextEncoding {

inline std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return std::string();

    int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                   nullptr, 0, nullptr, nullptr);
    if (size <= 0) return std::string();

    std::string utf8(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        &utf8[0], size, nullptr, nullptr);
    return utf8;
}

inline std::wstring fromUtf8(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();

    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                                   nullptr, 0);
    if (size <= 0) return std::wstring();

    std::wstring text(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                        &text[0], size);
    return text;
}

inline bool hasUtf8Bom(const std::string& bytes) {
    return bytes.size() >= 3 &&
           static_cast<unsigned char>(bytes[0]) == 0xEF &&
           static_cast<unsigned char>(bytes[1]) == 0xBB &&
           static_cast<unsigned char>(bytes[2]) == 0xBF;
}

// Contenu d'un fichier de l'application -> texte.
// Avec BOM : UTF-8. Sans BOM : ancien format ecrit par un wofstream (locale "C"),
// ou un octet = un caractere (les fichiers existants restent lisibles).
inline std::wstring decodeFileContent(const std::string& bytes) {
    if (hasUtf8Bom(bytes)) {
        return fromUtf8(bytes.substr(3));
    }
    std::wstring text;
    text.reserve(bytes.size());
    for (unsigned char c : bytes) {
        text += static_cast<wchar_t>(c);
    }
    return text;
}

// Texte -> contenu de fichier (UTF-8 avec BOM).
inline std::string encodeFileContent(const std::wstring& text) {
    return std::string("\xEF\xBB\xBF") + toUtf8(text);
}

} // namespace TextEncoding
