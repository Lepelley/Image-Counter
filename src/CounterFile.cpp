#include "CounterFile.h"

#include <fstream>

namespace CounterFile {

std::wstring sanitizeFileName(const std::wstring& name) {
    std::wstring clean = name;
    for (wchar_t& c : clean) {
        if (c == L'\\' || c == L'/' || c == L':' || c == L'*' ||
            c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|') {
            c = L'_';
        }
    }
    return clean;
}

bool write(const std::wstring& path, int value) {
    std::wofstream file(path);
    if (!file.is_open()) return false;
    file << value;
    file.close();
    return !file.fail();
}

std::optional<int> read(const std::wstring& path) {
    std::wifstream file(path);
    if (!file.is_open()) return std::nullopt;

    int value = 0;
    if (!(file >> value)) return std::nullopt;   // vide, texte, depassement
    if (value < 0) return std::nullopt;
    return value;
}

FILETIME lastWriteTime(const std::wstring& path) {
    FILETIME ft = {};
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile != INVALID_HANDLE_VALUE) {
        GetFileTime(hFile, nullptr, nullptr, &ft);
        CloseHandle(hFile);
    }
    return ft;
}

} // namespace CounterFile
