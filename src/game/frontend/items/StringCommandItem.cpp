#include "Items.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/StringCommand.hpp"
#include "imgui.h"
#include "core/frontend/CompactUI.hpp"

namespace YimMenu
{
	StringCommandItem::StringCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<StringCommand>(id)),
	    m_LabelOverride(label_override)
	{
		m_SearchCommand = id;
	}

	void StringCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("Comando de texto desconhecido!");
			return;
		}

		std::string current_value = m_Command->GetString();
		char buffer[256];
		memset(buffer, 0, sizeof(buffer));
		memcpy(buffer, current_value.c_str(), std::min(current_value.size(),sizeof(buffer)-1));

        const auto label = m_LabelOverride.value_or(m_Command->GetLabel());
        CompactUI::Row row(label.c_str());
		if (!row.Open()) ImGui::SetNextItemWidth(300.0f);
		if (ImGui::InputText(row.Label(), buffer, sizeof(buffer)))
		{
			m_Command->SetStringValue(buffer);
		}
	}
}
