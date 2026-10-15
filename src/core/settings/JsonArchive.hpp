#pragma once
#include <Windows.h>
#include <filesystem>
#include <optional>
#include <fstream>
#include <nlohmann/json.hpp>

namespace YimMenu::JsonArchive
{
    inline nlohmann::json Read(const std::filesystem::path& path)
    {
        if (std::filesystem::file_size(path) > 8 * 1024 * 1024) throw std::runtime_error("Arquivo de configurações muito grande");
        std::ifstream input(path);
        auto value = nlohmann::json::parse(input);
        if (!value.is_object()) throw std::invalid_argument("Estrutura de configurações inválida");
        return value;
    }
    inline void Write(const std::filesystem::path& path, const nlohmann::json& value)
    {
        if (!value.is_object()) throw std::invalid_argument("Estrutura de configurações inválida");
        auto temp = path; temp += L".tmp";
        {
            std::ofstream output(temp, std::ios::binary | std::ios::trunc);
            output << value.dump(4);
            output.flush();
            if (!output) throw std::runtime_error("Não foi possível gravar as configurações");
        }
        if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Não foi possível substituir o arquivo de configurações");
    }
    inline void WriteWithBackup(const std::filesystem::path& path, const nlohmann::json& value)
    {
        std::optional<nlohmann::json> previous;
        if (std::filesystem::exists(path))
        {
            try { previous = Read(path); }
            catch (const nlohmann::json::exception&) {}
            catch (const std::invalid_argument&) {} // Never replace a good backup with corrupt input.
        }
        if (previous && *previous == value) return;
        if (previous) { auto backup = path; backup += L".bak"; Write(backup, *previous); }
        Write(path, value);
    }
    inline std::string ProfileKey(const std::string& name)
    {
        if (name.empty() || name.size() > 80 || name.find_first_not_of(" \t\r\n") == std::string::npos)
            throw std::invalid_argument("Informe um nome de perfil com até 80 bytes");
        constexpr char hex[] = "0123456789abcdef";
        std::string key;
        for (unsigned char c : name) { key += hex[c >> 4]; key += hex[c & 15]; }
        return key;
    }
}
