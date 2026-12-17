#pragma once
// ============================================================================
// Export CSV de l'historique des detections. Aucune dependance a l'interface :
// MainWindow choisit le fichier, ce module produit et ecrit le contenu.
//
// Format : separateur ';' (Excel en francais), fin de ligne CRLF, fichier en
// UTF-8 avec BOM pour que les accents et les caracteres speciaux des titres de
// fenetre s'affichent correctement dans Excel.
// ============================================================================

#include "ImageCounter.h"

#include <string>
#include <vector>

namespace HistoryCsv {

// Entoure le champ de guillemets (et double ceux qu'il contient) s'il contient
// un ';', un guillemet ou un saut de ligne.
// Un champ qui commence par = + - @ (ou tabulation / retour chariot) recoit une
// apostrophe devant, pour qu'Excel ne l'execute pas comme une formule.
// Sinon le champ est inchange.
std::wstring escapeField(const std::wstring& field);

// Pourcentage entier d'un score entre 0 et 1, tronque comme dans l'interface
// (0.857 -> 85) mais sans l'erreur des flottants (0.29 -> 29, pas 28).
int confidencePercent(double confidence);

// Une ligne de donnees, sans fin de ligne.
std::wstring formatEntry(const DetectionEntry& entry);

// En-tete + une ligne par entree, chaque ligne terminee par CRLF.
std::wstring build(const std::vector<DetectionEntry>& history);

// Conversion UTF-16 -> UTF-8.
std::string toUtf8(const std::wstring& text);

// Ecrit le fichier (UTF-8 avec BOM). Retourne false en cas d'echec.
bool writeFile(const std::wstring& path, const std::vector<DetectionEntry>& history);

} // namespace HistoryCsv
