#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

typedef std::pair<std::vector<std::wstring>, std::unordered_map<std::wstring, std::wstring>> parsed_raw_args_t;

class CliParser {
   public:
    CliParser();
    void parse_from_cli();

    [[nodiscard]] std::filesystem::path get_infra_dll() const;
    [[nodiscard]] std::filesystem::path get_db_path() const;
    [[nodiscard]] std::wstring get_file_suffix() const { return get_with_default(L"suffix", L"_kgg-dec"); }
    [[nodiscard]] bool get_scan_all_file_ext() const { return get_with_default(L"scan-all-file-ext", L"0") == L"1"; };
    [[nodiscard]] std::vector<std::wstring> get_input_files() const { return positional_args_; }

   private:
    std::vector<std::wstring> positional_args_{};
    std::unordered_map<std::wstring, std::wstring> named_args_{};

    static parsed_raw_args_t parse();
    [[nodiscard]] std::wstring get_with_default(const std::wstring& key, const std::wstring& default_value) const {
        if (const auto& it = named_args_.find(key); it != named_args_.end()) {
            return it->second;
        }
        return default_value;
    }
};
