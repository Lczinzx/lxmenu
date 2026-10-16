#include "Items.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "core/frontend/CompactUI.hpp"

namespace YimMenu
{
	BoolCommandItem::BoolCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<BoolCommand>(id)),
	    m_LabelOverride(label_override)
	{
		m_SearchCommand = id;
	}

	void BoolCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("Desconhecido!");
			return;
		}

		bool enabled = m_Command->GetState();
		CompactUI::Row row(m_LabelOverride.has_value() ? m_LabelOverride.value().data() : m_Command->GetLabel().data(), 18.f);
        bool changed;
        if (row.Open())
        {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 2));
            changed = ImGui::Checkbox(row.Label(), &enabled);
            ImGui::PopStyleVar();
            if (row.LabelClicked()) { enabled = !enabled; changed = true; }
        }
        else changed = ImGui::Toggle(row.Label(), &enabled);
		if (changed)
			m_Command->SetState(enabled);

		// TODO: refactor this

		auto windowLabel = std::format("Atalho: {}", m_Command->GetLabel());

		if (ImGui::IsItemHovered() || row.LabelHovered())
		{
			ImGui::SetTooltip("%s", m_Command->GetDescription().data());
			if (GetAsyncKeyState(VK_OEM_3) & 0x8000)
				ImGui::OpenPopup(std::format("Atalho: {}", m_Command->GetLabel()).data());
		}

		ImGui::SetNextWindowSize(ImVec2(500, 120));
		if (ImGui::BeginPopupModal(windowLabel.data(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::BulletText("Passe o cursor sobre o nome do comando para alterar o atalho");
			ImGui::BulletText("Pressione uma tecla registrada para remov\u00ea-la");
			ImGui::Separator();


			ImGui::Spacing();
			if (ImGui::Button("Fechar") || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
				ImGui::CloseCurrentPopup();

			ImGui::EndPopup();
		}
	}
}
