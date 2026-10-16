#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/frontend/Menu.hpp"
#include "core/frontend/CompactUI.hpp"

namespace YimMenu
{
	Group::Group(const std::string& name, int items_per_column) :
	    m_Name(name),
	    m_ItemsPerColumn(items_per_column)
	{
		m_SearchLabel = m_Name;
	}

	void Group::Draw()
	{
		if (!m_Name.empty())
		{
			ImGui::PushFont(Menu::Font::g_ChildTitleFont);
			ImGui::Text("%s", m_Name.c_str());
			ImGui::PopFont();
			if (!CompactUI::Active()) ImGui::Separator();
			ImGui::Spacing();
		}

		int item_count = 0;

		ImGui::BeginGroup();
		for (auto& item : m_Items)
		{
			if (!item->CanDraw())
				continue;

			ImGui::PushID(item.get());
			item->Draw();
			ImGui::PopID();
			item_count++;

			if (!CompactUI::Active() && m_ItemsPerColumn != -1 && item_count % m_ItemsPerColumn == 0)
			{
				ImGui::EndGroup();
				ImGui::SameLine();
				ImGui::BeginGroup();
			}
		}
		ImGui::EndGroup();
        if (CompactUI::Active()) ImGui::Dummy(ImVec2(0, 12));
	}
}
