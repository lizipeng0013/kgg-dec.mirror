#include "cli.h"

#include <Windows.h>
#include <clocale>

// clang-format off
#include <shlobj.h>
#include <knownfolders.h>
// clang-format on

CliParser::CliParser() {
    SetConsoleOutputCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF8");
}

void CliParser::parse_from_cli() {
    int argc;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    std::vector<std::wstring> positional_args{};
    std::unordered_map<std::wstring, std::wstring> named_args{};

    bool positional_only{false};
    for (int i = 1; i < argc; i++) {
        std::wstring arg{argv[i]};
        if (arg == L"--") {
            positional_only = true;
            continue;
        }

        if (!positional_only && arg.starts_with(L"--")) {
            auto pos = arg.find(L'=');
            if (pos != std::wstring::npos) {
                named_args[arg.substr(2, pos - 2)] = arg.substr(pos + 1);
            } else if (++i < argc) {
                named_args[arg.substr(2)] = argv[i];
            } else {
                named_args[arg.substr(2)] = L"";
            }
        } else {
            positional_args.push_back(arg);
        }
    }
    LocalFree(argv);

    positional_args_ = positional_args;
    named_args_ = named_args;
}

std::filesystem::path CliParser::get_infra_dll() const {
    std::filesystem::path infra_dll_path{get_with_default(L"infra-dll", L"infra.dll")};
    return absolute(infra_dll_path);
}

std::filesystem::path CliParser::get_db_path() const {
    std::filesystem::path kugou_db{};
    if (const auto& it = named_args_.find(L"db"); it != named_args_.end()) {
        kugou_db = std::filesystem::path{it->second};
    } else {
        PWSTR pAppDirPath{};
        SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &pAppDirPath);
        kugou_db = std::filesystem::path{pAppDirPath} / L"Kugou8" / L"KGMusicV3.db";
        CoTaskMemFree(pAppDirPath);
    }

    return absolute(kugou_db);
}
