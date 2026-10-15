#pragma once
#include "ReliablePacketReader.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace YimMenu
{
	struct PackedEventRecord
	{
		std::uint16_t eventId;
		std::uint32_t eventIndex;
		std::uint32_t handledBits;
		std::uint32_t payloadBits;
		std::vector<std::uint8_t> payload;
	};

	// Complete the inspection before the caller dispatches any event. The source
	// frame and cursor remain intact when a declared section or record is truncated.
	inline std::optional<std::vector<PackedEventRecord>> ReadPackedEvents(rage::datBitBuffer buffer)
	{
		if (!HasPacketBits(buffer, 20)
		    || buffer.m_BitOffset > std::numeric_limits<std::uint32_t>::max() - buffer.m_MaxBit)
			return std::nullopt;
		const auto count = buffer.Read<unsigned>(5);
		const auto size = buffer.Read<unsigned>(15);
		if (size > 7296 || !HasPacketBits(buffer, size)) return std::nullopt;
		const auto end = buffer.m_BitsRead + size;
		buffer.m_MaxBit = end; // No field may read past this packed section.
		std::vector<PackedEventRecord> records;
		records.reserve(std::min(count, size / 40));
		// Retain the base menu's section/padding interpretation. Its loop started
		// at 39 bits, but an event also needs the following optional-field flag.
		while (end - buffer.m_BitsRead >= 39)
		{
			const auto before = buffer.m_BitsRead;
			if (!HasPacketBits(buffer, 40)) return std::nullopt;
			PackedEventRecord record{};
			record.eventId = buffer.Read<std::uint16_t>(7);
			record.eventIndex = buffer.Read<std::uint32_t>(9);
			record.handledBits = buffer.Read<std::uint32_t>(8);
			record.payloadBits = buffer.Read<std::uint32_t>(15);
			const auto extra = buffer.Read<bool>(1);
			if (extra)
			{
				if (!HasPacketBits(buffer, 16)) return std::nullopt;
				buffer.Read<unsigned>(16);
			}
			if (!HasPacketBits(buffer, record.payloadBits)) return std::nullopt;
			// ReadArray copies unconditionally. Bounded scalar reads also ensure
			// the unused bits in the final byte cannot contain stack garbage.
			record.payload.resize((record.payloadBits + 7) / 8 + 1, 0);
			const auto bytes = record.payloadBits / 8;
			for (unsigned index = 0; index < bytes; ++index)
				record.payload[index] = buffer.Read<std::uint8_t>(8);
			if (const auto tail = record.payloadBits % 8)
				record.payload[bytes] = static_cast<std::uint8_t>(buffer.Read<unsigned>(tail) << (8 - tail));
			const auto consumed = 40 + (extra ? 16u : 0u) + record.payloadBits;
			if (buffer.m_BitsRead != before + consumed || buffer.m_BitsRead > end)
				return std::nullopt;
			records.push_back(std::move(record));
		}
		return records;
	}
}
