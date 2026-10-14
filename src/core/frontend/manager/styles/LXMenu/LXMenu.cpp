#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

namespace YimMenu
{
	void RenderLXMenuTheme()
	{
		SyncColorCommandsToStyle();
		const auto display = ImGui::GetIO().DisplaySize;
		const ImVec2 size(std::min(920.0f, std::max(300.0f, display.x - 32.0f)),
		    std::min(620.0f, std::max(300.0f, display.y - 32.0f)));
		ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos((display - size) * 0.5f, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(620.0f, size.x), std::min(400.0f, size.y)),
		    ImVec2(std::max(size.x, display.x - 16.0f), std::max(size.y, display.y - 16.0f)));
		if (!ImGui::Begin("lxmenu###LXMenu", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::End();
			return;
		}

		if (Menu::Font::g_ChildTitleFont) ImGui::PushFont(Menu::Font::g_ChildTitleFont);
		ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "lx");
		ImGui::SameLine(0, 0);
		ImGui::TextUnformatted("menu");
		if (Menu::Font::g_ChildTitleFont) ImGui::PopFont();
		ImGui::SameLine();
		ImGui::TextDisabled("/ EDI\u00c7\u00c3O VERMELHA");
		ImGui::Separator();
		const float footerHeight = ImGui::GetFrameHeightWithSpacing();
		const float sidebarWidth = ImGui::GetWindowWidth() < 700.0f ? 130.0f : 180.0f;
		const float panelHeight = std::max(1.0f, ImGui::GetContentRegionAvail().y - footerHeight);
		if (ImGui::BeginChild("##lxNavigation", ImVec2(sidebarWidth, panelHeight), ImGuiChildFlags_Borders))
		{
			ImGui::TextDisabled("NAVEGA\u00c7\u00c3O");
			ImGui::Separator();
			int index = 0;
			for (const auto& submenu : UIManager::GetSubmenus())
			{
				ImGui::PushID(index++);
				if (ImGui::Selectable(Localization::Text(submenu->m_Name.c_str()), submenu == UIManager::GetActiveSubmenu(), 0, ImVec2(0, 34)))
				{
					UIManager::SetActiveSubmenu(submenu);
					UIManager::SetShowContentWindow(true);
				}
				ImGui::PopID();
			}
		}
		ImGui::EndChild();
		ImGui::SameLine();
		if (ImGui::BeginChild("##lxContent", ImVec2(0, panelHeight)))
		{
			if (const auto active = UIManager::GetActiveSubmenu())
			{
				ImGui::TextUnformatted(Localization::Text(active->m_Name.c_str()));
				ImGui::Separator();
				const float rightEdge = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
				int index = 0;
				for (const auto& category : active->m_Categories)
				{
					if (!category) continue;
					const float width = std::min(category->GetLength() + 12.0f, ImGui::GetContentRegionAvail().x);
					ImGui::PushID(index++);
					const bool selected = category == active->GetActiveCategory();
					if (selected) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
					if (ImGui::Button(Localization::Text(category->m_Name.c_str()), ImVec2(width, 36))) active->SetActiveCategory(category);
					if (selected) ImGui::PopStyleColor();
					ImGui::PopID();
					if (category != active->m_Categories.back())
					{
						const auto next = std::find(active->m_Categories.begin(), active->m_Categories.end(), category) + 1;
						if (next != active->m_Categories.end() && *next && ImGui::GetCursorPosX() + width + ImGui::GetStyle().ItemSpacing.x + (*next)->GetLength() + 12.0f <= rightEdge)
							ImGui::SameLine();
					}
				}
				ImGui::Separator();
				if (ImGui::BeginChild("##lxOptions", ImVec2(0, 0)))
				{
					const auto font = UIManager::GetOptionsFont();
					if (font) ImGui::PushFont(font);
					active->Draw();
					if (font) ImGui::PopFont();
				}
				ImGui::EndChild();
			}
		}
		ImGui::EndChild();
		ImGui::Separator();
		ImGui::TextDisabled("INSERT / Ctrl+\\  |  lxmenu");
		ImGui::End();
	}
}
