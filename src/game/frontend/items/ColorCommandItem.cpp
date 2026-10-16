#include "Items.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "core/frontend/CompactUI.hpp"

namespace YimMenu
{
	ColorCommandItem::ColorCommandItem(joaat_t id, std::optional<std::string> labelOverride) :
	    m_Command(Commands::GetCommand<ColorCommand>(id)),
	    m_LabelOverride(labelOverride)
	{
		m_SearchCommand = id;
	}

	void ColorCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("Seletor de cor desconhecido!");
			return;
		}

		auto color = m_Command->GetState();
		auto label = m_LabelOverride.has_value() ? m_LabelOverride.value().c_str() : m_Command->GetLabel().c_str();

        CompactUI::Row row(label);
		if (!row.Open()) ImGui::SameLine();

		if (!row.Open()) ImGui::SetNextItemWidth(150);
		if (ImGui::ColorButton(row.Label(),color,0,row.Open()?ImVec2(ImGui::GetContentRegionAvail().x,28):ImVec2(0,0)))
		{
			ImGui::OpenPopup(label);
		}

		if (ImGui::BeginPopup(label))
		{
			if (ImGui::ColorPicker4("##picker", (float*)&color))
			{
				m_Command->SetState(color);
			}
			ImGui::EndPopup();
		}
	}
}
