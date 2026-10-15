#pragma once
#include <string>
namespace YimMenu
{
	class IntCommand
	{
		int m_State;
	public:
		IntCommand(std::string, std::string, std::string, int, int, int value) : m_State(value) {}
		int GetState() const { return m_State; }
		void SetState(int value) { m_State = value; }
	};
}
