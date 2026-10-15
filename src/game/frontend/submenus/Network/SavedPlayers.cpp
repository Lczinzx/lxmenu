#include "SavedPlayers.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/frontend/widgets/imgui_colors.h"
#include "core/frontend/Notifications.hpp"
#include "game/backend/SavedPlayers.hpp"
#include "game/backend/SavedPlayerStore.hpp"
#include "game/gta/Network.hpp"
#include "game/pointers/Pointers.hpp"

namespace YimMenu::Submenus
{
	static std::uint64_t g_SelectedRid = 0;
	static std::optional<SavedPlayerStore::Record> g_SelectedPlayer;
	static char g_SelectedPlayerName[24]{};
	static char g_NameToSearch[24]{};
	static bool g_OnlineOnly = false;
	static bool g_TrackedOnly = false;

	static ImColor GetStatusCircleColor(const SavedPlayerData* data)
	{
		if (!data->m_FetchedData)
			return ImGui::Colors::Gray;
		else if (data->m_FetchedData->m_GameState == FetchedPlayerData::GameState::INVALID)
			return ImGui::Colors::Red;
		else if (data->m_FetchedData->m_GameState == FetchedPlayerData::GameState::PUBLIC)
			return ImGui::Colors::Green;
		else
			return ImGui::Colors::Yellow;
	}

	static bool ShouldRenderPlayer(std::string_view name, std::string_view search)
	{
		return MatchesSearch(std::string(name), std::string(search));
	}

	static void RenderPlayerItem(std::uint64_t rid, const SavedPlayerStore::Record* data)
	{
		ImGui::PushID(std::to_string(rid).c_str());

		constexpr float circle_size = 7.5f;
		auto cursor_pos = ImGui::GetCursorScreenPos();

		// render status circle
		ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(cursor_pos.x + 4.f + circle_size, cursor_pos.y + 4.f + circle_size), circle_size, GetStatusCircleColor(data));

		// we need some padding
		ImVec2 cursor = ImGui::GetCursorPos();
		ImGui::SetCursorPos(ImVec2(cursor.x + 25.f, cursor.y));

		if (ImGui::Selectable(data->m_Name.data(), rid == g_SelectedRid))
		{
			g_SelectedRid = rid;
			g_SelectedPlayer = *data;
			strncpy(g_SelectedPlayerName, data->m_Name.c_str(), sizeof(g_SelectedPlayerName) - 1);
			g_SelectedPlayerName[sizeof(g_SelectedPlayerName) - 1] = '\0';
		}

		if (data->m_FetchedData && ImGui::IsItemHovered())
			ImGui::SetTooltip("%s", FetchedPlayerData::GameStateToString(data->m_FetchedData->m_GameState).data());

		ImGui::PopID();
	}

	static void RenderPlayerList()
	{
		ImGui::SetNextItemWidth(200.f);
		ImGui::InputTextWithHint("Buscar", "Buscar", g_NameToSearch, sizeof(g_NameToSearch));
		ImGui::Checkbox("Somente online", &g_OnlineOnly);
		ImGui::SameLine();
		ImGui::Checkbox("Somente acompanhados", &g_TrackedOnly);

		if (ImGui::BeginListBox("###player-list", {180, -100 /* static_cast<float>(*Pointers.ScreenResY - 700 - 38 * 4) */}))
		{
			const auto players = SavedPlayers::GetSavedPlayers();

			if (players.size() == 0)
			{
				ImGui::TextDisabled("Nenhum jogador salvo");
				ImGui::EndListBox();
				return;
			}

			const auto visible = FilterSavedPlayers(players, g_NameToSearch, g_OnlineOnly, g_TrackedOnly);
			ImGui::Text("Exibindo %zu de %zu", visible.size(), players.size());
			for (const auto rid : visible) RenderPlayerItem(rid, &players.at(rid));

			ImGui::EndListBox();
		}
	}

	static void RenderPlayerEditor()
	{
		if (!g_SelectedPlayer || g_SelectedRid == 0)
			return;
		const auto live = SavedPlayers::GetPlayerData(g_SelectedRid);
		if (!live || live->generation != g_SelectedPlayer->generation)
		{
			g_SelectedPlayer.reset(); g_SelectedRid = 0;
			return;
		}
		if (live->m_Name != g_SelectedPlayer->m_Name)
		{
			strncpy(g_SelectedPlayerName, live->m_Name.c_str(), sizeof(g_SelectedPlayerName) - 1);
			g_SelectedPlayerName[sizeof(g_SelectedPlayerName) - 1] = '\0';
		}
		g_SelectedPlayer = live;

		if (ImGui::BeginChild("##player-editor", {500, -100 /* static_cast<float>(*Pointers.ScreenResY - 688 - 38 * 4) */}, 0, ImGuiWindowFlags_NoBackground))
		{
			ImGui::SetNextItemWidth(180.f);
			if (ImGui::InputText("Nome", g_SelectedPlayerName, sizeof(g_SelectedPlayerName)))
			{
				g_SelectedPlayer->m_Name = g_SelectedPlayerName;
				SavedPlayers::EditPlayer(g_SelectedRid, g_SelectedPlayer->generation, g_SelectedPlayer->m_Name, std::nullopt);
			}

			const std::uint64_t old_rid = g_SelectedRid;
			auto candidate_rid = old_rid;
			ImGui::SetNextItemWidth(180.0f);
			if (ImGui::InputScalar("ID Rockstar", ImGuiDataType_U64, &candidate_rid))
			{
				if (SavedPlayers::UpdateRockstarId(old_rid, candidate_rid, g_SelectedPlayer->generation))
				{
					g_SelectedRid = candidate_rid;
					g_SelectedPlayer = SavedPlayers::GetPlayerData(g_SelectedRid);
				}
				else Notifications::Show("Jogadores salvos", "ID inválido, já salvo ou registro alterado. A seleção foi preservada.", NotificationType::Error);
			}
			if (!g_SelectedPlayer) { ImGui::EndChild(); return; }
			if (ImGui::Checkbox("Acompanhar jogador", &g_SelectedPlayer->m_TrackPlayer))
				SavedPlayers::EditPlayer(g_SelectedRid, g_SelectedPlayer->generation, std::nullopt, g_SelectedPlayer->m_TrackPlayer);

			if (g_SelectedPlayer->m_FetchedData)
			{
				auto& data = *g_SelectedPlayer->m_FetchedData;
				ImGui::Text("Tipo de sess\u00e3o: %s", FetchedPlayerData::GameStateToString(data.m_GameState).data());
				ImGui::Text("Anfitri\u00e3o da sess\u00e3o: %s", data.m_HostOfSession ? "Sim" : "N\u00e3o");
				ImGui::Text("Est\u00e1 observando: %s", data.m_Spectating ? "Sim" : "N\u00e3o");
				ImGui::Text("\u00c9 sala de atividade: %s", data.m_InTransition ? "Sim" : "N\u00e3o");
				ImGui::Text("Anfitri\u00e3o da sala de atividade: %s", data.m_HostOfTransition ? "Sim" : "N\u00e3o");
				if (data.m_MissionType != FetchedPlayerData::MissionType::NONE)
				{
					ImGui::Text("Tipo de miss\u00e3o: %s", FetchedPlayerData::MissionTypeToString(data.m_MissionType).data());
					if (data.m_MissionName)
						ImGui::Text("Nome da miss\u00e3o: %s", data.m_MissionName->data());
					else
						; // TODO: add fetch mission name
				}
			}
			else
			{
				ImGui::TextDisabled("Dados ainda n\u00e3o obtidos");
			}

			if (ImGui::Button("Entrar"))
			{
				FiberPool::Push([rid = g_SelectedRid, generation = g_SelectedPlayer->generation] {
					const auto current = SavedPlayers::GetPlayerData(rid);
					if (current && current->generation == generation) Network::JoinRockstarId(rid);
				});
			}

			if (ImGui::Button("Salvar"))
			{
				SavedPlayers::Save();
			}
			ImGui::SameLine();
			if (ImGui::Button("Remover"))
			{
				SavedPlayers::RemovePlayerData(g_SelectedRid, g_SelectedPlayer->generation);
				g_SelectedPlayer.reset();
				g_SelectedRid = 0;
			}
		}
		ImGui::EndChild();
	}

	static void RenderSavedPlayers()
	{
		RenderPlayerList();
		ImGui::SameLine();
		RenderPlayerEditor();
	}

	static void RenderAddNewPlayer()
	{
		static char name_buf[24]{};

		ImGui::SetNextItemWidth(180.0f);
		ImGui::InputText("Nome de usu\u00e1rio", name_buf, sizeof(name_buf));
		ImGui::SameLine();
		if (ImGui::Button("Adicionar"))
			FiberPool::Push([username = std::string(name_buf)] {
				auto rid = YimMenu::Network::ResolveRockstarId(username);
				if (rid)
				{
					SavedPlayers::AddPlayerData(*rid, username);
				}
				else
				{
					Notifications::Show("Jogadores salvos", "N\u00e3o foi poss\u00edvel obter o ID Rockstar pelo nome de usu\u00e1rio", NotificationType::Error);
				}
			});
	}

	std::shared_ptr<Category> BuildSavedPlayersMenu()
	{
		auto menu = std::make_shared<Category>("Saved Players");
		auto players = std::make_shared<Group>("Jogadores");
		auto new_player = std::make_shared<Group>("Novo");
		auto tracking = std::make_shared<Group>("Acompanhamento");
		auto notifications = std::make_shared<Group>("Notifica\u00e7\u00f5es");

		players->AddItem(std::make_shared<ImGuiItem>([] {
			RenderSavedPlayers();
		}));

		new_player->AddItem(std::make_shared<ImGuiItem>([] {
			RenderAddNewPlayer();
		}));

		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifywhenjoinable"_J));
		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifywhenunjoinable"_J));
		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifywhenonline"_J));
		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifywhenoffline"_J));
		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifyonseschange"_J));
		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifyonmischange"_J));
		notifications->AddItem(std::make_shared<BoolCommandItem>("playerdbnotifyonjoblobby"_J));

		auto update = std::make_shared<Group>("", 1);
		update->AddItem(std::make_shared<BoolCommandItem>("playerdbautoupdate"_J, "Atualiza\u00e7\u00e3o autom\u00e1tica"));
		update->AddItem(std::make_shared<CommandItem>("playerdbupdatenow"_J, "Atualizar agora"));

		tracking->AddItem(std::move(update));
		tracking->AddItem(std::make_shared<BoolCommandItem>("playerdbnotify"_J, "Notifica\u00e7\u00f5es de acompanhamento"));
		tracking->AddItem(std::make_shared<ConditionalItem>("playerdbnotify"_J, std::move(notifications)));

		menu->AddItem(players);
		menu->AddItem(new_player);
		menu->AddItem(tracking);

		return menu;
	}
}
