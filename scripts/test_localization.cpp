// ============================================================================
// Tests de localisation : toutes les cles doivent exister en FR et en EN.
// ============================================================================
#include "test_framework.h"
#include "ImageCounter.h"
#include <string>
#include <vector>

namespace {

// Liste complete des cles utilisees par l'application.
// Toute nouvelle cle ajoutee dans Localization.cpp doit etre ajoutee ici.
const std::vector<std::wstring>& toutesLesCles() {
    static const std::vector<std::wstring> cles = {
        L"app_title", L"counter", L"new_counter", L"target_window",
        L"load_image", L"quick_capture", L"select_zone", L"settings",
        L"start", L"stop", L"reset", L"counter_label", L"status",
        L"status_waiting", L"status_ready", L"status_scanning",
        L"status_stopped", L"status_image_loaded", L"status_window_selected",
        L"status_waiting_reference", L"reference_image", L"current_capture",
        L"rename_tab", L"new_name", L"ok", L"cancel", L"apply", L"default",
        L"error", L"warning", L"validation", L"error_load_image",
        L"error_no_reference", L"error_no_window", L"error_need_one_tab",
        L"error_scan_interval", L"error_cooldown", L"theme", L"theme_system",
        L"theme_light", L"theme_dark", L"language", L"settings_title",
        L"tab_detection", L"tab_region", L"tab_counter", L"tab_advanced",
        L"threshold", L"scan_interval", L"cooldown", L"detect_multiple",
        L"detection_info", L"seconds_short", L"seconds_cooldown",
        L"status_settings_updated", L"status_defaults_reset",
        L"capture_region", L"full_window", L"custom_region", L"pick_region",
        L"region_x", L"region_y", L"region_w", L"region_h", L"region_preview",
        L"counter_value", L"counter_step", L"sound_section", L"sound_enabled",
        L"sound_type", L"sound_beep", L"sound_ding", L"sound_notification",
        L"test_sound", L"save_section", L"auto_save", L"auto_save_info",
        L"save_path", L"match_method", L"use_grayscale", L"debug_mode",
        L"appearance_section", L"export_log", L"edit_counter_title",
        L"new_value", L"history", L"export_csv", L"clear_history", L"close",
        L"history_empty", L"confirm_clear_history", L"confirmation",
        L"hotkey_increment", L"clear", L"counter_name"
    };
    return cles;
}

std::string enAscii(const std::wstring& s) {
    std::string out;
    for (wchar_t c : s) out += (c < 128 ? static_cast<char>(c) : '?');
    return out;
}

} // namespace

TEST(toutes_les_cles_existent_en_francais) {
    auto& loc = Localization::getInstance();
    loc.setLanguage(Language::French);

    for (const auto& cle : toutesLesCles()) {
        std::wstring valeur = loc.get(cle);
        // get() renvoie la cle elle-meme quand la traduction est absente
        if (valeur == cle) {
            ::testing::reportFailure(__FILE__, __LINE__,
                "cle FR manquante : " + enAscii(cle));
        }
        CHECK(!valeur.empty());
    }
}

TEST(toutes_les_cles_existent_en_anglais) {
    auto& loc = Localization::getInstance();
    loc.setLanguage(Language::English);

    for (const auto& cle : toutesLesCles()) {
        std::wstring valeur = loc.get(cle);
        if (valeur == cle) {
            ::testing::reportFailure(__FILE__, __LINE__,
                "cle EN manquante : " + enAscii(cle));
        }
        CHECK(!valeur.empty());
    }

    loc.setLanguage(Language::French);
}

TEST(le_changement_de_langue_change_les_textes) {
    auto& loc = Localization::getInstance();

    loc.setLanguage(Language::French);
    CHECK_EQ(static_cast<int>(loc.getLanguage()), static_cast<int>(Language::French));
    std::wstring fr = loc.get(L"start");

    loc.setLanguage(Language::English);
    CHECK_EQ(static_cast<int>(loc.getLanguage()), static_cast<int>(Language::English));
    std::wstring en = loc.get(L"start");

    CHECK(fr != en);
    CHECK(fr == L"Démarrer");
    CHECK(en == L"Start");

    loc.setLanguage(Language::French);
}

TEST(cle_inconnue_retourne_la_cle) {
    auto& loc = Localization::getInstance();
    std::wstring valeur = loc.get(L"cle_qui_nexiste_pas_12345");
    CHECK(valeur == L"cle_qui_nexiste_pas_12345");
}

TEST(les_onglets_des_parametres_sont_traduits) {
    auto& loc = Localization::getInstance();
    for (auto langue : {Language::French, Language::English}) {
        loc.setLanguage(langue);
        std::wstring compteur = loc.get(L"tab_counter");
        std::wstring detection = loc.get(L"tab_detection");
        std::wstring zone = loc.get(L"tab_region");
        std::wstring avance = loc.get(L"tab_advanced");

        CHECK(compteur != detection);
        CHECK(zone != avance);
        CHECK(!compteur.empty());
    }
    loc.setLanguage(Language::French);
}

TEST(les_unites_sont_bien_en_secondes) {
    auto& loc = Localization::getInstance();

    loc.setLanguage(Language::French);
    std::wstring intervalle = loc.get(L"seconds_short");
    std::wstring cooldown = loc.get(L"seconds_cooldown");

    // Les libelles doivent mentionner les secondes, plus les millisecondes
    CHECK(intervalle.find(L"ms") == std::wstring::npos);
    CHECK(cooldown.find(L"ms") == std::wstring::npos);
    CHECK(intervalle.find(L"s") != std::wstring::npos);
    CHECK(cooldown.find(L"300") != std::wstring::npos);
}
