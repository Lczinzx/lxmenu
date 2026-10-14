#pragma once
#include "Command.hpp"
#include <mutex>

namespace YimMenu
{
	class BoolCommand : public Command
	{
	protected:
		virtual void OnEnable() {};
		virtual void OnDisable() {};
		virtual void OnCall() override;
		virtual void SaveState(nlohmann::json& value) override;
		virtual void LoadState(nlohmann::json& value) override;

		bool m_State = false;

	private:
		mutable std::mutex m_StateMutex;
		bool m_AppliedState = false;
		bool m_TransitionQueued = false;
		bool m_ShuttingDown = false;
		void ApplyPendingState();

	public:
		BoolCommand(std::string name, std::string label, std::string description, bool def_value = false);
		bool GetState();
		void SetState(bool state);
		void Initialize();
		void Shutdown();
		// returns true unless there's a pending OnEnable()/OnDisable() call that hasn't run yet
		bool IsReady();
	};
}
