#pragma once
#include "game/gta/Vehicle.hpp"
namespace YimMenu
{
	struct Ped : Entity
	{
		using Entity::Entity;
		Vehicle GetVehicle() { ++SelfUpdateTest::vehicleReads; return Vehicle(SelfUpdateTest::vehicleHandle); }
	};
}
