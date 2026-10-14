#include "Onboarding.hpp"
#include "GUI.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/BoolCommand.hpp"
#include "game/backend/AnticheatBypass.hpp"
#include "game/pointers/Pointers.hpp"
#include <shellapi.h>

namespace YimMenu
{
	static BoolCommand _OnboardingComplete{"$onboardingcomplete", "", ""};

	void ProcessOnboarding()
	{
		if (_OnboardingComplete.GetState())
			return;

		static bool ensure_popup_open = [] {
			ImGui::OpenPopup("lxmenu — informações importantes");
			GUI::SetOnboarding(true);
			return true;
		}();

		const auto window_size = ImVec2{700, 500};
		const auto window_position = ImVec2{(*Pointers.ScreenResX - window_size.x) / 2, (*Pointers.ScreenResY - window_size.y) / 2};

		ImGui::SetNextWindowSize(window_size, ImGuiCond_Once);
		ImGui::SetNextWindowPos(window_position, ImGuiCond_Once);

		if (ImGui::BeginPopupModal("lxmenu — informações importantes", nullptr, ImGuiWindowFlags_NoSavedSettings))
		{
			ImGui::TextWrapped("%s",
			    "Bem-vindo ao lxmenu! Pressione INSERT ou Ctrl+\\ para abrir o menu. "
			    "O uso do menu em sessões protegidas pelo BattlEye é limitado. A conexão pode ser encerrada após poucos minutos, "
			    "e novas entradas podem ser temporariamente bloqueadas. Esta interface não corrige essa limitação. "
			    "Escolha abaixo a preferência de busca de sessões. Essa escolha não garante permanência online.");
			static int value = 1;
			ImGui::RadioButton("Sessões com usuários de menus compatíveis", &value, 0);
			ImGui::SameLine();
			ImGui::RadioButton("Sessões convencionais (conexão instável)", &value, 1);
			ImGui::TextWrapped("%s",
			    "Você pode mudar essa preferência em Rede > Simulação de dados > Entrar apenas em sessões compatíveis. "
			    "As configurações do lxmenu são salvas em uma pasta própria. Use apenas arquivos cuja origem você conhece.");
			if (ImGui::Button("Fechar"))
			{
				Commands::GetCommand<BoolCommand>("cheaterpool"_J)->SetState(!value);
				_OnboardingComplete.SetState(true);
				GUI::SetOnboarding(false);
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}
}
