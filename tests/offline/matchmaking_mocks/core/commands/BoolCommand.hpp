#pragma once
#include <string>
namespace YimMenu
{
	class BoolCommand
	{
		bool m_State = false;
	public:
		BoolCommand(std::string, std::string, std::string) {}
		bool GetState() const { return m_State; }
		void SetState(bool value) { m_State = value; }
	};
}
