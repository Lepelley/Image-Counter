#pragma once
// ============================================================================
// Fichiers compteur : lecture / ecriture de la valeur d'un compteur et
// detection des modifications externes. Aucune dependance a l'interface, ce
// module est teste directement par la suite de tests.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <optional>
#include <string>

namespace CounterFile {

// Remplace les caracteres interdits dans un nom de fichier Windows
// (\ / : * ? " < > |) par '_'.
std::wstring sanitizeFileName(const std::wstring& name);

// Ecrit la valeur dans le fichier (le fichier est remplace).
// Retourne false si le fichier n'a pas pu etre ecrit.
bool write(const std::wstring& path, int value);

// Lit la valeur du compteur.
// Retourne std::nullopt si le fichier est absent, vide, illisible, hors des
// limites d'un int ou contient une valeur negative : l'appelant garde alors
// son compteur actuel au lieu de le remettre a zero.
std::optional<int> read(const std::wstring& path);

// Date de derniere modification du fichier (FILETIME a zero s'il n'existe pas).
FILETIME lastWriteTime(const std::wstring& path);

} // namespace CounterFile
