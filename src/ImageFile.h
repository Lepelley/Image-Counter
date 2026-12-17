#pragma once
// Lecture / ecriture d'images avec un chemin Windows large (accents, emoji...).
// cv::imread / cv::imwrite attendent un chemin dans la page de codes locale :
// un chemin UTF-8 echoue des que le dossier contient un caractere non ASCII
// (par exemple un profil utilisateur accentue). On passe donc par des flux
// ouverts avec le chemin large, et par imdecode / imencode.
#include <opencv2/opencv.hpp>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace ImageFile {

inline cv::Mat read(const std::wstring& path, int flags = cv::IMREAD_COLOR) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return cv::Mat();
    std::vector<uchar> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.empty()) return cv::Mat();
    try {
        return cv::imdecode(bytes, flags);
    } catch (const cv::Exception&) {
        return cv::Mat();
    }
}

// Ecrit au format donne par l'extension (".png" par exemple).
inline bool write(const std::wstring& path, const cv::Mat& image) {
    if (image.empty()) return false;
    size_t dot = path.rfind(L'.');
    if (dot == std::wstring::npos) return false;
    // Extension (".png"...) : seuls les caracteres ASCII sont acceptes
    std::string ext;
    for (size_t i = dot; i < path.size(); ++i) {
        if (path[i] > 127) return false;
        ext += static_cast<char>(path[i]);
    }
    try {
        std::vector<uchar> bytes;
        if (!cv::imencode(ext, image, bytes)) return false;
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file) return false;
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        file.flush();
        return static_cast<bool>(file);
    } catch (const cv::Exception&) {
        return false;
    }
}

} // namespace ImageFile
