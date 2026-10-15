#pragma once
#include "types/rage/vector.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace YimMenu
{
	struct PlayerIdentity
	{
		std::uint64_t epoch = 0, generation = 0, rid = 0;
		std::uint8_t slot = 255;
		bool operator==(const PlayerIdentity&) const = default;
		explicit operator bool() const { return generation != 0 && slot < 32; }
	};
	// Own every displayed value. This never owns GTA's player allocation.
	struct PlayerInfoSnapshot
	{
		PlayerIdentity identity;
		std::string name, platformLabel, platformValue, externalAddress;
		bool host = false, local = false, modder = false, invincible = false;
		bool pedAvailable = false, distanceAvailable = false;
		int rank = 0, rp = 0, money = 0, health = 0, maxHealth = 0;
		rage::fvector3 position{};
		float distance = 0.f, latency = -1.f, packetLoss = -1.f;
	};
	using PlayerInfoList = std::vector<PlayerInfoSnapshot>;
	using PlayerInfoListSnapshot = std::shared_ptr<const PlayerInfoList>;
	// Called only by the script-fiber refresh job, never by Draw().
	void SamplePlayerInfo(PlayerInfoSnapshot& snapshot);
}
