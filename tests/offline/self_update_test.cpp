#include <iostream>
#include <stdexcept>
#ifndef SELF_UPDATE_SOURCE
#define SELF_UPDATE_SOURCE "../../src/game/backend/Self.cpp"
#endif
#include SELF_UPDATE_SOURCE
void check(bool ok, const char* text)
{
	if (!ok) throw std::runtime_error(text);
	std::cout << "PASS " << text << '\n';
}
int main() try
{
	using namespace YimMenu;
	using namespace SelfUpdateTest;
	check(!Self::GetVehicle().IsValid(), "fresh cache has no vehicle");
	CPed ped;
	factory.m_LocalPed = &ped; pedHandle = 1; playerId = 2; vehicleHandle = 44;
	Self::Update();
	check(Self::GetPed().IsValid() && Self::GetPlayer().GetHandle() == 2 && Self::GetVehicle().GetHandle() == 44, "valid ped updates player and current vehicle normally");
	factoryPointer = nullptr; pedHandle = 0;
	const auto reads = vehicleReads;
	Self::Update();
	check(!Self::GetPed().IsValid() && !Self::GetVehicle().IsValid(), "missing ped factory clears cached vehicle during transition");
	check(vehicleReads == reads, "invalid ped never queries vehicle native wrapper");
	factoryPointer = &factory; factory.m_LocalPed = nullptr;
	Self::Update();
	check(!Self::GetVehicle().IsValid(), "empty local ped keeps cache empty");
	factory.m_LocalPed = &ped; pedHandle = 3; vehicleHandle = 55;
	Self::Update();
	check(Self::GetVehicle().GetHandle() == 55, "new valid ped replaces stale transition state");
	vehicleHandle = 0;
	Self::Update();
	check(!Self::GetVehicle().IsValid(), "leaving a vehicle with valid ped clears cached vehicle as before");
}
catch (const std::exception& error)
{
	std::cerr << "FAIL " << error.what() << '\n';
	return 1;
}
