#pragma once
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace YimMenu
{
	// File editing only. Compilation and execution stay in the existing Lua APIs.
	class LuaDraft
	{
		std::filesystem::path m_Path;
		std::string m_Original;

		static std::filesystem::path CheckedPath(const std::filesystem::path& root, const std::filesystem::path& path)
		{
			namespace fs = std::filesystem;
			auto folder = fs::canonical(root);
			auto target = fs::absolute(path).lexically_normal();
			auto relative = target.lexically_relative(folder);
			if (relative.empty() || relative.has_root_path() || *relative.begin() == ".." || target.extension() != ".lua")
				throw std::runtime_error("O arquivo deve estar dentro da pasta de scripts Lua.");
			for (const auto& component : relative.parent_path())
				if (component.string().contains("include"))
					throw std::runtime_error("Arquivos de bibliotecas include n\u00e3o podem ser editados aqui.");
			if (fs::canonical(target.parent_path()) != target.parent_path() || fs::is_symlink(fs::symlink_status(target)))
				throw std::runtime_error("O caminho do script n\u00e3o pode usar links de arquivos ou pastas.");
			return target;
		}

		static void WriteAtomically(const std::filesystem::path& target, std::string_view text, bool replace)
		{
			static std::atomic<unsigned long> sequence = 0;
			struct TemporaryFile
			{
				std::filesystem::path path;
				HANDLE handle = INVALID_HANDLE_VALUE;
				~TemporaryFile()
				{
					if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
					if (!path.empty()) DeleteFileW(path.c_str());
				}
			} temporary;
			for (int attempt = 0; attempt < 8; ++attempt)
			{
				auto candidate = target;
				candidate += L".lxmenu-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++sequence) + L".tmp";
				temporary.handle = CreateFileW(candidate.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
				if (temporary.handle != INVALID_HANDLE_VALUE)
				{
					temporary.path = std::move(candidate);
					break;
				}
				if (GetLastError() != ERROR_FILE_EXISTS && GetLastError() != ERROR_ALREADY_EXISTS)
					break;
			}
			if (temporary.handle == INVALID_HANDLE_VALUE)
				throw std::runtime_error("N\u00e3o foi poss\u00edvel criar o arquivo tempor\u00e1rio. Verifique o acesso \u00e0 pasta.");
			DWORD written = 0;
			if (!WriteFile(temporary.handle, text.data(), static_cast<DWORD>(text.size()), &written, nullptr)
			    || written != text.size() || !FlushFileBuffers(temporary.handle))
				throw std::runtime_error("Falha ao gravar o script. O arquivo anterior foi preservado.");
			CloseHandle(temporary.handle);
			temporary.handle = INVALID_HANDLE_VALUE;
			const bool committed = replace
			    ? ReplaceFileW(target.c_str(), temporary.path.c_str(), nullptr, REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr)
			    : MoveFileExW(temporary.path.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH);
			if (!committed)
				throw std::runtime_error("N\u00e3o foi poss\u00edvel salvar. Verifique se j\u00e1 existe um arquivo com esse nome ou se ele est\u00e1 bloqueado.");
			temporary.path.clear();
		}

	public:
		static constexpr std::size_t MaxSize = 256 * 1024;

		static std::string FileName(std::string_view name)
		{
			if (name.ends_with(".lua")) name.remove_suffix(4);
			if (name.empty() || name.size() > 80 || name.front() == ' ' || name.back() == ' ')
				throw std::runtime_error("Use um nome de 1 a 80 caracteres, sem espa\u00e7os nas extremidades.");
			for (const unsigned char value : name)
				if (!((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || (value >= '0' && value <= '9') || value == '_' || value == '-' || value == ' '))
					throw std::runtime_error("Use somente letras sem acento, n\u00fameros, espa\u00e7os, _ e - no nome.");
			std::string upper(name);
			std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char value) { return value >= 'a' && value <= 'z' ? value - 'a' + 'A' : value; });
			if (upper == "CON" || upper == "PRN" || upper == "AUX" || upper == "NUL"
			    || (upper.size() == 4 && (upper.starts_with("COM") || upper.starts_with("LPT")) && upper.back() >= '0' && upper.back() <= '9'))
				throw std::runtime_error("Esse nome \u00e9 reservado pelo Windows. Escolha outro nome.");
			return std::string(name) + ".lua";
		}

		static std::string Read(const std::filesystem::path& path)
		{
			std::ifstream file(path, std::ios::binary | std::ios::ate);
			if (!file) throw std::runtime_error("N\u00e3o foi poss\u00edvel abrir o script.");
			auto size = file.tellg();
			if (size < 0 || size > MaxSize) throw std::runtime_error("O editor aceita scripts de at\u00e9 256 KiB.");
			std::string text(static_cast<std::size_t>(size), '\0');
			file.seekg(0);
			if (!text.empty() && !file.read(text.data(), static_cast<std::streamsize>(text.size())))
				throw std::runtime_error("N\u00e3o foi poss\u00edvel ler o script inteiro.");
			if (text.find('\0') != std::string::npos) throw std::runtime_error("O editor aceita somente scripts de texto.");
			return text;
		}

		void Open(const std::filesystem::path& root, const std::filesystem::path& path, std::string& text)
		{
			auto target = CheckedPath(root, path);
			if (!std::filesystem::is_regular_file(target)) throw std::runtime_error("O script selecionado n\u00e3o \u00e9 um arquivo de texto.");
			auto source = Read(target);
			m_Path = std::move(target);
			m_Original = source;
			text = std::move(source);
		}

		std::filesystem::path Save(const std::filesystem::path& root, std::string_view name, std::string_view text)
		{
			if (text.size() > MaxSize || text.find('\0') != std::string_view::npos)
				throw std::runtime_error("O editor aceita scripts de texto de at\u00e9 256 KiB.");
			std::filesystem::path target;
			if (m_Path.empty())
			{
				auto filename = FileName(name);
				auto disabled = std::filesystem::canonical(root) / "disabled";
				std::filesystem::create_directory(disabled);
				target = CheckedPath(root, disabled / filename);
				if (std::filesystem::exists(std::filesystem::symlink_status(target)))
					throw std::runtime_error("J\u00e1 existe um script com esse nome. Abra-o no editor ou escolha outro nome.");
			}
			else
			{
				target = CheckedPath(root, m_Path);
				if (Read(target) != m_Original)
					throw std::runtime_error("O script foi alterado fora do editor. Reabra-o antes de salvar para preservar as altera\u00e7\u00f5es externas.");
			}
			WriteAtomically(target, text, !m_Path.empty());
			m_Path = target;
			m_Original = text;
			return target;
		}

		const std::filesystem::path& Path() const { return m_Path; }
		bool Dirty(std::string_view text) const { return text != m_Original; }
	};
}
