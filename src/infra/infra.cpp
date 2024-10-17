#include "infra.h"
#include "sqlite_error.h"
#include "sqlite_fn.h"

#include <windows.h>

namespace Infra {

HMODULE g_mod_infra_dll;
sqlite3_open_v2_t sqlite3_open_v2;
sqlite3_key_t sqlite3_key;
sqlite3_prepare_v2_t sqlite3_prepare_v2;
sqlite3_step_t sqlite3_step;
sqlite3_column_text_t sqlite3_column_text;
sqlite3_close_v2_t sqlite3_close_v2;
sqlite3_finalize_t sqlite3_finalize;

bool g_init_sqlite_ok = []() {
    g_mod_infra_dll = LoadLibraryA("infra.dll");
    if (g_mod_infra_dll == nullptr) {
        return false;
    }

    sqlite3_open_v2 = reinterpret_cast<sqlite3_open_v2_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_open_v2"));
    sqlite3_key = reinterpret_cast<sqlite3_key_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_key"));
    sqlite3_prepare_v2 = reinterpret_cast<sqlite3_prepare_v2_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_prepare_v2"));
    sqlite3_step = reinterpret_cast<sqlite3_step_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_step"));
    sqlite3_column_text =
        reinterpret_cast<sqlite3_column_text_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_column_text"));
    sqlite3_close_v2 = reinterpret_cast<sqlite3_close_v2_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_close_v2"));
    sqlite3_finalize = reinterpret_cast<sqlite3_finalize_t>(GetProcAddress(g_mod_infra_dll, "sqlite3_finalize"));

    return sqlite3_open_v2 && sqlite3_key && sqlite3_prepare_v2 && sqlite3_step && sqlite3_column_text &&
           sqlite3_close_v2 && sqlite3_finalize;
}();

SQLite::SQLite(const std::filesystem::path& db_path) {
    ok_ = false;
    int rc{-1};
    if (!g_init_sqlite_ok) {
        return;
    }

    auto db_path_u8 = db_path.generic_u8string();
    rc = sqlite3_open_v2(reinterpret_cast<const char*>(db_path_u8.c_str()), &db_, SQLITE_OPEN_READONLY, nullptr);
    if (rc != SQLITE_OK) {
        return;
    }

    rc = sqlite3_key(db_, "7777B48756BA491BB4CEE771A3E2727E", 0x20);
    if (rc != SQLITE_OK) {
        return;
    }

    ok_ = true;
}

kgm_ekey_db_t SQLite::dump_ekey(int& error) {
    if (ok_ == false) {
        error = SQLITE_ERROR;
        return {};
    }

    int rc{-1};
    sqlite3_stmt* stmt{nullptr};

    rc = sqlite3_prepare_v2(db_,
                            "select EncryptionKeyId, EncryptionKey from ShareFileItems"
                            " where EncryptionKey != ''",
                            -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        error = rc;
        return {};
    }

    kgm_ekey_db_t result{};
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const auto* ekey_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        const auto* ekey = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        result[ekey_id] = ekey;
    }

    if (rc != SQLITE_DONE) {
        error = rc;
    }

    sqlite3_finalize(stmt);
    error = 0;
    return result;
}

SQLite::~SQLite() {
    if (db_ != nullptr) {
        sqlite3_close_v2(db_);
        db_ = nullptr;
    }
}

}  // namespace Infra
