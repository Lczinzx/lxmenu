#pragma once
#include "core/frontend/manager/UIManager.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/Command.hpp"
#include <set>
#include <algorithm>
namespace YimMenu
{
        struct NavigationEntry
        {
            std::string id, label, path, description;
            std::shared_ptr<Submenu> submenu;
            std::shared_ptr<Category> category;
        };
        inline std::vector<NavigationEntry> BuildNavigationIndex()
        {
            std::vector<NavigationEntry> entries;
            std::set<std::string> seen;
            for (const auto& sub : UIManager::GetSubmenus())
            {
                if (sub->m_Name == "Central") continue;
                for (const auto& cat : sub->m_Categories)
                {
                    const std::string path = std::string(Localization::Text(sub->m_Name.c_str())) + " / " + Localization::Text(cat->m_Name.c_str());
                    entries.push_back({"area:" + sub->m_Name + "/" + cat->m_Name, Localization::Text(cat->m_Name.c_str()), path, {}, sub, cat});
                    std::function<void(const std::shared_ptr<UIItem>&, const std::string&)> visit;
                    visit = [&](const auto& item, const std::string& location) {
                        if (!item) return;
                        std::string id, label = Localization::Text(item->SearchLabel().c_str()), description;
                        if (auto hash = item->SearchCommand())
                            if (auto* cmd = Commands::GetCommand(*hash)) { id = cmd->GetName(); label = cmd->GetLabel(); description = cmd->GetDescription(); }
                        if (id.empty() && !label.empty()) id = "item:" + sub->m_Name + "/" + cat->m_Name + "/" + location + "/" + label;
                        if (!id.empty() && seen.insert(id).second) entries.push_back({id, label, location, description, sub, cat});
                        for (const auto& child : item->SearchChildren()) visit(child, label.empty() ? location : location + " / " + label);
                    };
                    for (const auto& item : cat->GetItems()) visit(item, path);
                }
            }
            std::ranges::sort(entries, {}, &NavigationEntry::label);
            return entries;
        }
}
