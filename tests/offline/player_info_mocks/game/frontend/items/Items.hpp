#pragma once
#include "core/frontend/manager/UIManager.hpp"
#include "core/util/Joaat.hpp"
namespace YimMenu
{
	class PlayerCommand;
	struct ImGuiItem : UIItem { std::function<void()> callback; ImGuiItem(std::function<void()> cb) : callback(std::move(cb)) {} void Draw() override { callback(); } };
	using Group = Category;
	struct BoolCommandItem : UIItem { BoolCommandItem(joaat_t, std::optional<std::string> = {}) {} };
	struct ListCommandItem : UIItem { ListCommandItem(joaat_t, std::optional<std::string> = {}) {} };
	struct Vector3CommandItem : UIItem { Vector3CommandItem(joaat_t, std::optional<std::string> = {}) {} };
	struct PlayerCommandItem : UIItem
	{
		PlayerCommand* m_Command;
		std::optional<std::string> m_LabelOverride;
		PlayerCommandItem(joaat_t, std::optional<std::string> = {});
		void Draw() override;
	};
}
