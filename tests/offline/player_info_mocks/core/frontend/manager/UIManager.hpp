#pragma once
#include "imgui.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace YimMenu
{
	enum class UITheme { LXMenu = 1 };
	struct UIItem
	{
		std::optional<std::uint32_t> m_SearchCommand;
		virtual ~UIItem() = default;
		virtual void Draw() {}
	};
	struct Category : UIItem
	{
		std::vector<std::shared_ptr<UIItem>> items;
		Category(std::string, int=0) {}
		void AddItem(std::shared_ptr<UIItem> item) { items.push_back(std::move(item)); }
		void PrependItem(std::shared_ptr<UIItem> item) { items.insert(items.begin(), std::move(item)); }
		void Draw() override { for (const auto& item : items) item->Draw(); }
	};
	struct Submenu
	{
		std::vector<std::shared_ptr<Category>> m_Categories;
		Submenu(std::string, const char*) {}
		void AddCategory(std::shared_ptr<Category> category) { m_Categories.push_back(std::move(category)); }
	};
}
