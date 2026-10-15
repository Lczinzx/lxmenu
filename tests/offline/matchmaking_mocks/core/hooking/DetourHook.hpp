#pragma once
namespace YimMenu
{
	template<typename T> struct DetourHook
	{
		T callback;
		T Original() const { return callback; }
	};
	struct BaseHook
	{
		template<auto Function, typename T> static T* Get()
		{
			static T hook{Function};
			return &hook;
		}
	};
}
