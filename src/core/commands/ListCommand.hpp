#pragma once
#include "Command.hpp"
#include <mutex>

namespace YimMenu
{
	class ListCommand : public Command
	{
		mutable std::mutex m_StateMutex;

	protected:
		virtual void OnChange() {};
		virtual void OnCall() override;
		virtual void SaveState(nlohmann::json& value) override;
		virtual void LoadState(nlohmann::json& value) override;

		int m_State = 0;
		std::vector<std::pair<int, std::string>> m_List; // Own labels so snapshots survive dynamic replacement.

	public:
		ListCommand(std::string name, std::string label, std::string description, std::vector<std::pair<int, const char*>> list, int def_val = 0);
		int GetState();
		void SetState(int state);
		// Profile application runs on the script thread and must finish dependent
		// list updates before applying the next saved selector.
		void ApplyProfileState(int state);
		void SetList(std::vector<std::pair<int, const char*>> list);
		std::vector<std::pair<int, std::string>> GetList();
	};
}
