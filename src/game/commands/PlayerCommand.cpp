#include "PlayerCommand.hpp"

#include "game/backend/Players.hpp"
#include "game/backend/Self.hpp"
#include "core/frontend/QuickAccess.hpp"

namespace YimMenu
{
	PlayerAllCommand::PlayerAllCommand(std::string name, std::string label, std::string description, int num_args, PlayerCommand* parent) :
	    Command(name + "all", label, description, num_args),
	    m_PlayerCommand(parent)
	{
	}

	void PlayerAllCommand::OnCall()
	{
		std::vector<Player> validPlayers;
		auto players = Players::GetPlayers();
		validPlayers.reserve(players.size());
		for (auto& p : players)
		{
			if (p.second.IsValid() && (!Self::GetPlayer().IsValid() || p.second.GetId() != Self::GetPlayer().GetId()))
				validPlayers.push_back(p.second);
		}
		m_PlayerCommand->Call(validPlayers);
	}

	void PlayerCommand::OnCall(const std::vector<Player>& players)
	{
		for (auto& p : players)
			Call(p);
	}

	PlayerCommand::PlayerCommand(std::string name, std::string label, std::string description, int num_args, bool all_version) :
	    Command::Command(name, label, description, num_args + 1)
	{
		if (all_version)
			m_AllCommand = std::make_unique<PlayerAllCommand>(name, label, description, num_args, this);
	}

	void PlayerCommand::OnCall()
	{
		LOG(WARNING) << GetName() << " requires a player argument";
	}

	void PlayerCommand::Call(Player target)
	{
		QuickAccess::Get().Record(m_Name);
		OnCall(target);
	}

	void PlayerCommand::Call(const std::vector<Player>& targets)
	{
		QuickAccess::Get().Record(m_Name);
		OnCall(targets);
	}
}
