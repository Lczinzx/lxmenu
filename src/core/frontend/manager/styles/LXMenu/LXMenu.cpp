#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"
#include "game/frontend/submenus/QuickTools.hpp"
#include "core/frontend/CompactUI.hpp"

namespace YimMenu
{
    namespace
    {
        struct CompactLook
        {
            int vars = 0, colors = 0;
            void Var(ImGuiStyleVar key, float v) { ImGui::PushStyleVar(key,v); ++vars; }
            void Var(ImGuiStyleVar key, ImVec2 v) { ImGui::PushStyleVar(key,v); ++vars; }
            void Color(ImGuiCol key, ImVec4 v) { ImGui::PushStyleColor(key,v); ++colors; }
            CompactLook()
            {
                Var(ImGuiStyleVar_WindowPadding, {14,14});
                Var(ImGuiStyleVar_FramePadding, {10,7});
                Var(ImGuiStyleVar_ItemSpacing, {10,5});
                Var(ImGuiStyleVar_CellPadding, {0,4});
                Var(ImGuiStyleVar_WindowRounding, 8.f);
                Var(ImGuiStyleVar_ChildRounding, 4.f);
                Var(ImGuiStyleVar_FrameRounding, 4.f);
                Var(ImGuiStyleVar_WindowBorderSize, 1.f);
                Var(ImGuiStyleVar_ChildBorderSize, 1.f);
                Var(ImGuiStyleVar_FrameBorderSize, 1.f);
                // This preset owns its charcoal surfaces. The accent still
                // comes from the saved CheckMark color; other styles are untouched.
                Color(ImGuiCol_WindowBg, {12/255.f,13/255.f,16/255.f,1});
                Color(ImGuiCol_ChildBg, {18/255.f,19/255.f,23/255.f,1});
                Color(ImGuiCol_FrameBg, {28/255.f,29/255.f,35/255.f,1});
                Color(ImGuiCol_Button, {28/255.f,29/255.f,35/255.f,1});
                const auto accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
                const ImVec4 soft(accent.x*.25f,accent.y*.25f,accent.z*.25f,1.f);
                Color(ImGuiCol_FrameBgHovered,soft); Color(ImGuiCol_FrameBgActive,soft);
                Color(ImGuiCol_ButtonHovered,soft); Color(ImGuiCol_ButtonActive,soft);
                Color(ImGuiCol_Border, {44/255.f,45/255.f,53/255.f,1});
                Color(ImGuiCol_Text, {242/255.f,242/255.f,244/255.f,1});
                Color(ImGuiCol_TextDisabled, {180/255.f,180/255.f,193/255.f,1});
                ImGui::PushFont(Menu::Font::g_DefaultFont,14.f);
            }
            ~CompactLook() { ImGui::PopFont(); ImGui::PopStyleColor(colors); ImGui::PopStyleVar(vars); }
        };
        bool CompactNavigation(const char* label, bool selected, ImVec2 size, bool icon = false)
        {
            const auto accent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
            const ImVec4 soft(accent.x*.25f,accent.y*.25f,accent.z*.25f,1.f);
            ImGui::PushStyleColor(ImGuiCol_Button,selected ? soft : ImGui::GetStyleColorVec4(ImGuiCol_ChildBg));
            ImGui::PushStyleColor(ImGuiCol_Border,selected ? accent : ImVec4(0,0,0,0));
            const auto position = ImGui::GetCursorScreenPos();
            const bool pressed = ImGui::Button("##navigation",size);
            const auto textSize = ImGui::CalcTextSize(label,nullptr,false,icon ? 0.f : size.x-20.f);
            const ImVec2 textPosition(icon ? position.x+(size.x-textSize.x)*.5f : position.x+10,
                position.y+(size.y-textSize.y)*.5f);
            ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(),ImGui::GetFontSize(),textPosition,
                ImGui::GetColorU32(ImGuiCol_Text),label,nullptr,icon ? 0.f : size.x-20.f);
            ImGui::PopStyleColor(2);
            return pressed;
        }
    }
    void RenderLXCompactTheme()
    {
        SyncColorCommandsToStyle();
        CompactLook look;
        CompactUI::Scope compactControls;
        const auto display = ImGui::GetIO().DisplaySize;
        const ImVec2 size(std::max(1.f,std::min(960.f,display.x-24.f)),std::max(1.f,std::min(650.f,display.y-24.f)));
        static ImVec2 previousDisplay;
        const bool resized = previousDisplay.x>0 && (previousDisplay.x!=display.x || previousDisplay.y!=display.y);
        previousDisplay=display;
        ImGui::SetNextWindowSize(size,resized?ImGuiCond_Always:ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos((display-size)*.5f,resized?ImGuiCond_Always:ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(600.f,size.x),std::min(360.f,size.y)),ImVec2(std::max(1.f,display.x-16),std::max(1.f,display.y-16)));
        // New layout identity migrates old off-screen window coordinates once,
        // without deleting any saved preference or moving other styles.
        if (!ImGui::Begin("lxmenu###LXCompactV2",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoScrollbar)) { ImGui::End(); return; }
        const auto currentPosition = ImGui::GetWindowPos();
        const auto currentSize = ImGui::GetWindowSize();
        ImGui::SetWindowPos(ImVec2(std::clamp(currentPosition.x,8.f,std::max(8.f,display.x-currentSize.x-8)),
            std::clamp(currentPosition.y,8.f,std::max(8.f,display.y-currentSize.y-8))));
        const auto windowPosition = ImGui::GetWindowPos();
        ImGui::GetWindowDrawList()->AddRectFilled(windowPosition,ImVec2(windowPosition.x+ImGui::GetWindowWidth(),windowPosition.y+3),ImGui::GetColorU32(ImGuiCol_CheckMark),2.f);
        ImGui::PushFont(Menu::Font::g_DefaultFont,22.f);
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark),"LX");
        ImGui::SameLine(0,0); ImGui::TextUnformatted("MENU");
        ImGui::PopFont();
        ImGui::SameLine(0,12);
        ImGui::TextDisabled("/ COMPACTO");
        ImGui::Dummy(ImVec2(0,5));
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0,5));
        DrawQuickSearch();
        ImGui::Dummy(ImVec2(0,3));
        const float height = std::max(1.f, ImGui::GetContentRegionAvail().y - 32.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(6,6));
        if (ImGui::BeginChild("##compactAreas",ImVec2(55,height),ImGuiChildFlags_Borders))
        {
            for (const auto& submenu : UIManager::GetSubmenus())
            {
                ImGui::PushID(submenu.get());
                const std::string icon = submenu->m_Icon.empty() ? submenu->m_Name.substr(0, 1) : submenu->m_Icon;
                const bool useIconFont = !submenu->m_Icon.empty() && Menu::Font::g_AwesomeFont;
                if (useIconFont) ImGui::PushFont(Menu::Font::g_AwesomeFont,16.f);
                if (CompactNavigation(icon.c_str(),submenu == UIManager::GetActiveSubmenu(),ImVec2(41,40),true)) UIManager::SetActiveSubmenu(submenu);
                if (useIconFont) ImGui::PopFont();
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Localization::Text(submenu->m_Name.c_str()));
                ImGui::PopID();
            }
        }
        ImGui::EndChild(); ImGui::PopStyleVar(); ImGui::SameLine();
        const auto active = UIManager::GetActiveSubmenu();
        const float categoriesWidth = ImGui::GetWindowWidth() < 720.f ? 140.f : 175.f;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(10,10));
        if (ImGui::BeginChild("##compactCategories", ImVec2(categoriesWidth, height), ImGuiChildFlags_Borders) && active)
        {
            ImGui::TextWrapped("%s", Localization::Text(active->m_Name.c_str()));
            ImGui::Separator();
            for (const auto& category : active->m_Categories)
            {
                ImGui::PushID(category.get());
                const auto text = Localization::Text(category->m_Name.c_str());
                const float width = ImGui::GetContentRegionAvail().x;
                const auto textSize = ImGui::CalcTextSize(text,nullptr,false,std::max(1.f,width-20));
                if (CompactNavigation(text,category==active->GetActiveCategory(),ImVec2(width,std::max(36.f,textSize.y+14)))) active->SetActiveCategory(category);
                ImGui::PopID();
            }
        }
        ImGui::EndChild(); ImGui::PopStyleVar(); ImGui::SameLine();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(16,12));
        if (ImGui::BeginChild("##compactOptions", ImVec2(0, height), ImGuiChildFlags_Borders) && active)
        {
            if (auto category = active->GetActiveCategory())
            {
                ImGui::TextUnformatted(Localization::Text(category->m_Name.c_str()));
                ImGui::Separator();
                active->Draw();
            }
        }
        ImGui::EndChild(); ImGui::PopStyleVar();
        ImGui::Separator();
        ImGui::TextDisabled("INSERT / Ctrl+\\  |  Ajuda: Central > Guia");
        ImGui::End();
    }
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
