#pragma once
#include "core/util/Joaat.hpp"
namespace YimMenu
{
	struct Commands
	{
		template<typename T> static inline T* command = nullptr;
		template<typename T> static T* GetCommand(joaat_t) { return command<T>; }
	};
}
