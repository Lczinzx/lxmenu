#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "core/frontend/CompactUI.hpp"

namespace YimMenu
{
	ListCommandItem::ListCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<ListCommand>(id)),
	    m_LabelOverride(label_override)
	{
		m_SearchCommand = id;
	}

	void ListCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("Lista desconhecida!");
			return;
		}

		int current_val = m_Command->GetState();
		const auto list = m_Command->GetList();
        // Recompute from live state/list: scripts and settings can change either.
        m_SelectedItem = "";
        float width = 40.0f;
        for (const auto& item : list)
        {
            if (item.first == current_val) m_SelectedItem = item.second;
            width = std::max(width, ImGui::CalcTextSize(item.second.c_str()).x + 40.0f);
        }
        m_ItemWidth = static_cast<int>(width);

        const auto label = m_LabelOverride.value_or(m_Command->GetLabel());
        CompactUI::Row row(label.c_str());
		if (!row.Open()) ImGui::SetNextItemWidth(m_ItemWidth.value());
		if (ImGui::BeginCombo(row.Label(), m_SelectedItem.value().c_str()))
		{
			for (auto& el : list)
			{
				ImGui::PushID(el.first);
				if (ImGui::Selectable(el.second.c_str(), el.first == current_val))
				{
					current_val = el.first;
					m_Command->SetState(el.first);
				}

				if (el.first == current_val)
				{
					m_SelectedItem = el.second; // just in case
					ImGui::SetItemDefaultFocus();
				}
				ImGui::PopID();
			}
			ImGui::EndCombo();
		}
	}
}
