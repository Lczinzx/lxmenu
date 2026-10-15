#include "Info.hpp"

#include "core/frontend/Notifications.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/backend/Players.hpp"
#include "game/backend/SavedPlayers.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "types/network/CNetGamePlayer.hpp"
#include "types/network/rlGamerInfo.hpp"
#include <algorithm>

namespace YimMenu::Submenus
{
	std::shared_ptr<Category> BuildInfoMenu()
	{
		auto menu = std::make_shared<Category>("Info");

		auto teleportGroup = std::make_shared<Group>("Teletransporte");
		auto playerOptionsGroup = std::make_shared<Group>("Informa\u00e7\u00f5es");

        playerOptionsGroup->AddItem(std::make_shared<ImGuiItem>([] {
            Players::RequestInfoRefresh();
            const auto list = Players::GetInfoSnapshot();
            const auto selected = Players::GetSelectedIdentity();
            for (const auto& player : *list)
                if (player.identity == selected) { ImGui::Text("%s", player.name.c_str()); break; }
        }));
        playerOptionsGroup->AddItem(std::make_shared<BoolCommandItem>("spectate"_J));
        playerOptionsGroup->AddItem(std::make_shared<ImGuiItem>([] {
            Players::RequestInfoRefresh();
            const auto list = Players::GetInfoSnapshot();
            const auto selected = Players::GetSelectedIdentity();
            const auto found = std::ranges::find_if(*list, [&](const auto& player) { return player.identity == selected; });
            if (found != list->end())
            {
                const auto& player = *found;
                ImGui::Text("Nível: %d (%d RP)", player.rank, player.rp);
                ImGui::Text("Dinheiro: %d", player.money);
                if (player.pedAvailable)
                {
                    const auto percentage = player.maxHealth > 0 ? static_cast<float>(player.health) / player.maxHealth * 100.f : 0.f;
                    ImGui::Text("Vida: %d/%d (%.2f%%)", player.health, player.maxHealth, percentage);
                    ImGui::Text("Coordenadas: %.2f, %.2f, %.2f", player.position.x, player.position.y, player.position.z);
                    if (player.distanceAvailable) ImGui::Text("Distância: %.2f", player.distance);
                }
                else ImGui::Text("Personagem ausente ou excluído");
                const auto rid = std::to_string(player.identity.rid);
                ImGui::Text("ID Rockstar:");
                ImGui::SameLine();
                if (ImGui::SmallButton(rid.c_str())) ImGui::SetClipboardText(rid.c_str());
                if (!player.platformLabel.empty())
                {
                    ImGui::Text("%s", player.platformLabel.c_str());
                    ImGui::SameLine();
                    if (ImGui::SmallButton(player.platformValue.c_str())) ImGui::SetClipboardText(player.platformValue.c_str());
                }
                ImGui::Text("Endereço IP:");
                ImGui::SameLine();
                if (ImGui::SmallButton(player.externalAddress.c_str())) ImGui::SetClipboardText(player.externalAddress.c_str());
                if (ImGui::Button("Adicionar aos salvos"))
                    FiberPool::Push([identity = player.identity, name = player.name] {
                        if (Players::Resolve(identity).GetHandle()) SavedPlayers::AddPlayerData(identity.rid, name);
                    });
                ImGui::SameLine();
                if (ImGui::Button("Ver perfil do Social Club"))
                    FiberPool::Push([identity = player.identity] {
                        if (!Players::Resolve(identity).GetHandle()) return;
                        uint64_t handle[13]{};
                        NETWORK::NETWORK_HANDLE_FROM_PLAYER(identity.slot, handle, std::size(handle));
                        NETWORK::NETWORK_SHOW_PROFILE_UI(handle);
                    });
                ImGui::SameLine();
                if (ImGui::Button("Adicionar amigo"))
                    FiberPool::Push([identity = player.identity] {
                        if (!Players::Resolve(identity).GetHandle()) return;
                        uint64_t handle[13]{};
                        NETWORK::NETWORK_HANDLE_FROM_PLAYER(identity.slot, handle, std::size(handle));
                        NETWORK::NETWORK_ADD_FRIEND(handle, "");
                    });
                if (ImGui::Button("Mais informações")) ImGui::OpenPopup("Mais informações");
                ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
                if (ImGui::BeginPopupModal("Mais informações", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_Modal | ImGuiWindowFlags_AlwaysAutoResize))
                {
                    ImGui::Text("Latência média: %.2f", player.latency);
                    ImGui::Text("Perda de pacotes: %.2f", player.packetLoss);
                    ImGui::Spacing();
                    if (ImGui::Button("Fechar") || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left))) ImGui::CloseCurrentPopup();
                    ImGui::EndPopup();
                }
            }
            else ImGui::Text("Nenhum jogador ainda!");
        }));
		menu->AddItem(playerOptionsGroup);

		
		auto customPlayerTp = std::make_shared<Group>("", 1);
		customPlayerTp->AddItem(std::make_shared<Vector3CommandItem>("playertpcoord"_J, ""));
		customPlayerTp->AddItem(std::make_shared<PlayerCommandItem>("tpplayertocoord"_J, "Teletransporte"));
		auto tpToProperty = std::make_shared<Group>("", 1);
		tpToProperty->AddItem(std::make_shared<ListCommandItem>("sendtopropertyindex"_J, "##selproperty"));
		tpToProperty->AddItem(std::make_shared<PlayerCommandItem>("sendtoproperty"_J));
		auto tpToInterior = std::make_shared<Group>("", 1);
		tpToInterior->AddItem(std::make_shared<ListCommandItem>("sendtointeriorindex"_J, "##selinterior"));
		tpToInterior->AddItem(std::make_shared<PlayerCommandItem>("sendtointerior"_J));
		teleportGroup->AddItem(tpToProperty);
		teleportGroup->AddItem(tpToInterior);
		teleportGroup->AddItem(std::make_shared<PlayerCommandItem>("tptoplayer"_J, "Ir at\u00e9"));
		teleportGroup->AddItem(std::make_shared<PlayerCommandItem>("bring"_J));
		teleportGroup->AddItem(customPlayerTp);

		menu->AddItem(teleportGroup);

		return menu;
	}
}
