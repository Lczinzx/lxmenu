#pragma once
#include <string>
#include <vector>
#include <utility>
namespace YimMenu
{
	class ListCommand
	{
		int m_State = 0;
	public:
		ListCommand(std::string, std::string, std::string, std::vector<std::pair<int, const char*>>) {}
		int GetState() const { return m_State; }
		void SetState(int value) { m_State = value; }
	};
}
