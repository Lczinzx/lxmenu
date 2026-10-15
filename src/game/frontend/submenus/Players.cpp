#include "Players.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/Commands.hpp"

#include "Player/Info.hpp"
#include "Player/Toxic.hpp"
#include "Player/Troll.hpp"
#include "Player/Kick.hpp"
#include "core/frontend/widgets/imgui_colors.h"
#include "game/backend/PlayerData.hpp"
#include "game/backend/Players.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu::Submenus
{
	struct Tag
	{
		std::string Name;
		ImVec4 Color;
	};

	static std::vector<Tag> GetPlayerTags(const PlayerInfoSnapshot& player)
	{
		std::vector<Tag> tags;

		if (player.host)
			tags.push_back({"ANFITRI\u00c3O", ImGui::Colors::DeepSkyBlue});

		if (player.modder)
			tags.push_back({"MOD", ImGui::Colors::DeepPink});

		if (player.pedAvailable && player.invincible)
			tags.push_back({"INVENC\u00cdVEL", ImGui::Colors::Crimson});

		return tags;
	}

	static void DrawPlayerList(bool external = true, float offset = 15.0f)
	{
		YimMenu::Players::RequestInfoRefresh();
		const auto sortedPlayers = YimMenu::Players::GetInfoSnapshot();
		const auto selected = YimMenu::Players::GetSelectedIdentity();
		const char* selectedName = "Invalid";
		for (const auto& player : *sortedPlayers)
			if (player.identity == selected) selectedName = player.name.c_str();

		if (external)
		{
			ImGui::SetNextWindowPos(
			    ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x + offset, ImGui::GetWindowPos().y));
			ImGui::SetNextWindowSize(ImVec2(215, ImGui::GetWindowSize().y));
			ImGui::Begin("Lista de jogadores", nullptr, ImGuiWindowFlags_NoDecoration);

			BoolCommandItem("spectate"_J).Draw();
			for (const auto& player : *sortedPlayers)
			{
				const auto id = player.identity.slot;
				const auto& display_name = player.name;

				ImGui::PushID(id);
				if (ImGui::Selectable(display_name.c_str(), selected == player.identity))
				{
					YimMenu::Players::SetSelected(player.identity);
				}
				ImGui::PopID();

				auto tags = GetPlayerTags(player);

				auto old_item_spacing = ImGui::GetStyle().ItemSpacing.x;

				for (auto& tag : tags)
				{
					ImGui::SameLine();
					ImGui::PushStyleColor(ImGuiCol_Text, tag.Color);
					ImGui::Text("%s", ("[" + tag.Name + "]").c_str());
					ImGui::PopStyleColor();
					ImGui::GetStyle().ItemSpacing.x = 1;
				}

				ImGui::GetStyle().ItemSpacing.x = old_item_spacing;
			}
			ImGui::End();
		}
		else
		{
			if (ImGui::BeginCombo("Jogadores", selectedName))
			{
				for (const auto& player : *sortedPlayers)
				{
					ImGui::PushID(player.identity.slot);
					if (ImGui::Selectable(player.name.c_str(), selected == player.identity))
					{
						YimMenu::Players::SetSelected(player.identity);
					}
					ImGui::PopID();
				}
				ImGui::EndCombo();
			}
		}
	}

	Players::Players() :
		#define ICON_FA_USERS "\xef\x83\x80"
	    Submenu::Submenu("Players", ICON_FA_USERS)
	{
		AddCategory(std::move(BuildInfoMenu()));
		AddCategory(std::move(BuildTrollMenu()));
		AddCategory(std::move(BuildToxicMenu()));
		AddCategory(std::move(BuildKickMenu()));

		for (auto& category : m_Categories)
			category->PrependItem(std::make_shared<ImGuiItem>([] {
				auto style = Commands::GetCommand<ListCommand>("lxmenustyleselector"_J);
                DrawPlayerList(!style || style->GetState() != static_cast<int>(UITheme::LXMenu));
			}));
	}
}
