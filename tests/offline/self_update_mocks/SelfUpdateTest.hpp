#pragma once
struct CPed {};
struct CPedFactory { CPed* m_LocalPed = nullptr; };
namespace YimMenu::SelfUpdateTest
{
	inline CPedFactory factory;
	inline CPedFactory* factoryPointer = &factory;
	inline int pedHandle = 0, playerId = 0, vehicleHandle = 0, vehicleReads = 0;
}
namespace YimMenu { inline bool g_Running = false; }
