#include "PlayerInfoSnapshot.hpp"
#include "game/gta/Natives.hpp"
#include "types/script/globals/GPBD_FM.hpp"
namespace YimMenu
{
	void SamplePlayerInfo(PlayerInfoSnapshot& info)
	{
		const auto slot = info.identity.slot;
		if (const auto fm = GPBD_FM::Get())
		{
			const auto& stats = fm->Entries[slot].PlayerStats;
			info.rank = stats.Rank; info.rp = stats.RP; info.money = stats.Money;
		}
		info.latency = NETWORK::NETWORK_GET_AVERAGE_LATENCY(slot);
		info.packetLoss = NETWORK::NETWORK_GET_AVERAGE_PACKET_LOSS(slot);
		const auto ped = PLAYER::GET_PLAYER_PED_SCRIPT_INDEX(slot);
		if (!ped || !ENTITY::DOES_ENTITY_EXIST(ped)) return;
		info.pedAvailable = true; info.invincible = !ENTITY::GET_ENTITY_CAN_BE_DAMAGED(ped);
		info.health = ENTITY::GET_ENTITY_HEALTH(ped); info.maxHealth = ENTITY::GET_ENTITY_MAX_HEALTH(ped);
		info.position = ENTITY::GET_ENTITY_COORDS(ped, false);
		const auto self = PLAYER::PLAYER_PED_ID();
		if (self && ENTITY::DOES_ENTITY_EXIST(self))
		{
			info.distance = info.position.GetDistance(ENTITY::GET_ENTITY_COORDS(self, false)); info.distanceAvailable = true;
		}
	}
}
