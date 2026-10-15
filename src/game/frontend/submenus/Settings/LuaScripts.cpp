#include "LuaScripts.hpp"
#include "LuaDraft.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/scripting/LuaManager.hpp"
#include "core/frontend/widgets/imgui_colors.h"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include <shellapi.h>
#include <misc/cpp/imgui_stdlib.h>
#include <utility>

namespace YimMenu::Submenus
{
	static std::string GetScriptLabel(std::string_view path, bool disabled = false)
	{
		static const auto root = std::filesystem::canonical(FileMgr::GetProjectFolder("./scripts").Path());
		auto relative = std::filesystem::path(path).lexically_normal().lexically_relative(root);
		if (relative.empty() || *relative.begin() == "..")
			relative = std::filesystem::path(path).filename();
		if (disabled && *relative.begin() == "disabled")
			relative = relative.lexically_relative("disabled");
		return relative.generic_string();
	}

	static void DrawLoadedScript(std::shared_ptr<LuaScript>& script, std::shared_ptr<LuaScript>& selected_script)
	{
		auto label = GetScriptLabel(script->GetPath());
		if (script->GetLoadState() == LuaScript::LoadState::PAUSED)
			label += " (Pausado)";
		ImGui::PushID(script->GetPath().data());
		if (ImGui::Selectable(label.c_str(), script == selected_script))
			selected_script = script;
		ImGui::PopID();
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("%s", script->GetLoadState() == LuaScript::LoadState::PAUSED ? "Pausado. Selecione este script para retom\u00e1-lo." : script->GetPath().data());
	}

	static bool CheckLuaSyntax(std::string_view source)
	{
		if (source.size() > LuaDraft::MaxSize)
		{
			Notifications::Show("Editor Lua", "O editor aceita scripts de at\u00e9 256 KiB.", NotificationType::Error);
			return false;
		}
		auto state = luaL_newstate();
		if (!state)
		{
			Notifications::Show("Editor Lua", "N\u00e3o foi poss\u00edvel iniciar a verifica\u00e7\u00e3o de sintaxe.", NotificationType::Error);
			return false;
		}
		const auto result = luaL_loadbufferx(state, source.data(), source.size(), "rascunho", "t");
		std::string error;
		if (result != LUA_OK)
		{
			const auto message = lua_tostring(state, -1);
			error = message ? message : "N\u00e3o foi poss\u00edvel verificar a sintaxe.";
		}
		lua_close(state); // Parse only: never execute editor content on the render thread.
		if (!error.empty())
			Notifications::Show("Editor Lua", error, NotificationType::Error);
		return result == LUA_OK;
	}

	static void DrawLuaEditor(const std::shared_ptr<LuaScript>& selectedScript)
	{
		static LuaDraft draft;
		static std::string source;
		static std::string name = "novo_script";
		static std::optional<std::filesystem::path> requestedOpen;
		static bool requestedNew = false;
		static std::vector<std::filesystem::path> available;
		static std::vector<std::shared_ptr<LuaScript>> loaded;
		ImGui::Separator();
		if (!ImGui::CollapsingHeader("Editor de scripts Lua"))
			return;

		try
		{
			const auto root = FileMgr::GetProjectFolder("./scripts").Path();
			ImGui::TextWrapped("Edite scripts Lua do lxmenu. Salvar n\u00e3o executa o c\u00f3digo; novos scripts ficam desativados at\u00e9 voc\u00ea escolher carregar.");
			if (ImGui::Button("Novo script")) requestedNew = true;
			ImGui::SameLine();
			if (ImGui::BeginCombo("##luaeditoropen", "Abrir script para editar"))
			{
				try
				{
					if (ImGui::IsWindowAppearing()) available = LuaManager::DiscoverScripts(root);
					if (available.empty()) ImGui::TextDisabled("Nenhum script encontrado");
					for (const auto& path : available)
					{
						const auto label = GetScriptLabel(path.string());
						if (ImGui::Selectable(label.c_str(), path == draft.Path())) requestedOpen = path;
					}
				}
				catch (const std::exception&)
				{
					ImGui::TextDisabled("N\u00e3o foi poss\u00edvel listar os scripts.");
				}
				ImGui::EndCombo();
			}
			if (selectedScript)
			{
				if (ImGui::Button("Editar script selecionado")) requestedOpen = std::filesystem::path(selectedScript->GetPath());
			}

			bool replaceDraft = requestedNew || requestedOpen.has_value();
			if (replaceDraft && draft.Dirty(source))
			{
				if (!ImGui::IsPopupOpen("Descartar altera\u00e7\u00f5es do script?")) ImGui::OpenPopup("Descartar altera\u00e7\u00f5es do script?");
				replaceDraft = false;
			}
			if (ImGui::BeginPopupModal("Descartar altera\u00e7\u00f5es do script?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::TextUnformatted("H\u00e1 altera\u00e7\u00f5es n\u00e3o salvas no editor.");
				if (ImGui::Button("Descartar e continuar"))
				{
					replaceDraft = true;
					ImGui::CloseCurrentPopup();
				}
				ImGui::SameLine();
				if (ImGui::Button("Continuar editando"))
				{
					requestedOpen.reset();
					requestedNew = false;
					ImGui::CloseCurrentPopup();
				}
				ImGui::EndPopup();
			}
			if (replaceDraft)
			{
				const auto open = std::exchange(requestedOpen, std::nullopt);
				requestedNew = false;
				if (open)
				{
					draft.Open(root, *open, source);
					name = open->stem().string();
				}
				else
				{
					draft = LuaDraft{};
					source.clear();
					name = "novo_script";
				}
			}

			ImGui::BeginDisabled(!draft.Path().empty());
			ImGui::SetNextItemWidth(280.f);
			ImGui::InputText("Nome do arquivo (.lua)", &name);
			ImGui::EndDisabled();
			if (!draft.Path().empty()) ImGui::TextWrapped("Arquivo: %s", GetScriptLabel(draft.Path().string()).c_str());
			ImGui::TextDisabled("%zu / %zu bytes%s", source.size(), LuaDraft::MaxSize, draft.Dirty(source) ? " | Altera\u00e7\u00f5es n\u00e3o salvas" : "");
			ImGui::InputTextMultiline("##luadraftsource", &source, {-1.f, 240.f}, ImGuiInputTextFlags_AllowTabInput);
			if (ImGui::Button("Verificar sintaxe") && CheckLuaSyntax(source))
				Notifications::Show("Editor Lua", "Sintaxe Lua v\u00e1lida. O c\u00f3digo n\u00e3o foi executado.", NotificationType::Success);
			ImGui::SameLine();
			const bool save = ImGui::Button("Salvar script");
			ImGui::SameLine();
			const bool apply = ImGui::Button("Salvar e carregar / recarregar");
			if (save || (apply && CheckLuaSyntax(source)))
			{
				auto path = draft.Save(root, name, source);
				if (apply)
				{
					loaded.clear();
					LuaManager::ForAllLoadedScripts([](std::shared_ptr<LuaScript>& script) { loaded.push_back(script); });
					auto running = std::ranges::find_if(loaded, [&path](const auto& script) {
						std::error_code ec;
						return std::filesystem::equivalent(path, script->GetPath(), ec) && script->GetLoadState() != LuaScript::LoadState::UNLOADED;
					});
					if (running != loaded.end())
					{
						FiberPool::Push([script = *running, path] {
							if (script->GetLoadState() == LuaScript::LoadState::PAUSED) script->Resume();
							if (script->IsRunning()) script->Reload();
							else if (script->GetLoadState() == LuaScript::LoadState::UNLOADED) LuaManager::LoadScript(path.string());
						});
					}
					else
					{
						// Keep the editor attached to the enabled file after LuaManager's normal move.
						path = LuaManager::MoveScriptFile(path, root, true);
						draft.Open(root, path, source);
						LuaManager::LoadScript(path.string()); // The manager queues execution on its script thread.
					}
					Notifications::Show("Editor Lua", "Script salvo. Carregamento ou recarregamento solicitado.", NotificationType::Success);
				}
				else Notifications::Show("Editor Lua", "Script salvo. A execu\u00e7\u00e3o atual n\u00e3o foi alterada.", NotificationType::Success);
			}
		}
		catch (const std::exception& error)
		{
			Notifications::Show("Editor Lua", error.what(), NotificationType::Error);
		}
	}

	std::shared_ptr<Category> BuildLuaScriptsMenu()
	{
		auto menu = std::make_shared<Category>("Scripts Lua");

		static std::shared_ptr<LuaScript> selectedScript;

		menu->AddItem(std::make_unique<ImGuiItem>([] {
			ImGui::BeginGroup();
			const float height = 15 * ImGui::GetTextLineHeightWithSpacing();
			ImGui::TextUnformatted("Ativados");
			if (ImGui::BeginListBox("##enabledluascripts", {300.f, height}))
			{
				LuaManager::ForAllLoadedScripts([](std::shared_ptr<LuaScript>& script) {
					if (!LuaManager::IsIncludeScript(std::filesystem::path(script->GetPath())) && script->GetLoadState() != LuaScript::LoadState::UNLOADED)
						DrawLoadedScript(script, selectedScript);
				});
				ImGui::EndListBox();
			}
			ImGui::EndGroup();
			ImGui::SameLine();
			ImGui::BeginGroup();
			ImGui::TextUnformatted("Desativados");
			if (ImGui::BeginListBox("##disabledluascripts", {300.f, height}))
			{
				static std::optional<std::string> loadingScript;

				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::Colors::Gray.Value);
				LuaManager::ForAllUnloadedScripts([](LuaManager::UnloadedScript& script) {
					if (LuaManager::IsIncludeScript(std::filesystem::path(script.m_Path)))
						return;
					auto label = GetScriptLabel(script.m_Path, true);
					ImGui::PushID(script.m_Path.c_str());
					if (ImGui::Selectable(label.c_str(), false))
					{
						loadingScript = script.m_Path;
					}
					ImGui::PopID();

					if (ImGui::IsItemHovered())
					{
						ImGui::SetTooltip("Clique para ativar este script");
					}
				});
				ImGui::PopStyleColor();

				if (loadingScript)
				{
					LuaManager::LoadScript(*loadingScript);
					loadingScript = std::nullopt;
				}

				ImGui::EndListBox();
			}
			ImGui::EndGroup();

			if (ImGui::Button("Abrir pasta de scripts Lua"))
			{
				auto folder = std::filesystem::canonical(FileMgr::GetProjectFolder("./scripts").Path());
				auto result = ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
				if (reinterpret_cast<std::intptr_t>(result) <= 32)
					Notifications::Show("Scripts Lua", "N\u00e3o foi poss\u00edvel abrir a pasta de scripts", NotificationType::Error);
			}

			ImGui::BeginGroup();
			if (selectedScript && (selectedScript->GetLoadState() == LuaScript::LoadState::UNLOADED || LuaManager::IsIncludeScript(std::filesystem::path(selectedScript->GetPath()))))
				selectedScript.reset();

			if (selectedScript)
			{
				auto label = GetScriptLabel(selectedScript->GetPath());
				ImGui::Text("%s", label.c_str());

				bool paused = selectedScript->GetLoadState() == LuaScript::LoadState::PAUSED;
				bool running = selectedScript->IsRunning();
				ImGui::BeginDisabled(!paused && !running);
				if (ImGui::Button(paused ? "Retomar" : "Pausar"))
				{
					FiberPool::Push([script = selectedScript, paused] {
						if (paused)
							script->Resume();
						else
							script->Pause();
					});
				}
				ImGui::EndDisabled();
				ImGui::SameLine();
				ImGui::BeginDisabled(!running);
				if (ImGui::Button("Recarregar"))
				{
					FiberPool::Push([script = selectedScript] {
						script->Reload();
					});
				}
				ImGui::SameLine();
				if (ImGui::Button("Desativar"))
				{
					LuaManager::DisableScript(std::string(selectedScript->GetPath()));
				}
				ImGui::EndDisabled();
			}
			ImGui::EndGroup();
			DrawLuaEditor(selectedScript);
		}));

		return menu;
	}
}
