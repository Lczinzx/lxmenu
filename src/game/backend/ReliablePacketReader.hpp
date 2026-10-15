#pragma once
#include "types/rage/datBitBuffer.hpp"
#include <optional>
#include <vector>

namespace YimMenu
{
	inline bool HasPacketBits(const rage::datBitBuffer& buffer, unsigned bits)
	{
		return buffer.IsReadBuffer() && !buffer.IsSizeCalculator() && buffer.m_Data && buffer.m_BitsRead <= buffer.m_MaxBit
		    && bits <= buffer.m_MaxBit - buffer.m_BitsRead;
	}

	struct ReliableDeletionRecord
	{
		std::uint16_t objectId;
		unsigned bitOffset;
	};

	// Inspect a copy: incomplete input must not partially rewrite the game frame.
	inline std::optional<std::vector<ReliableDeletionRecord>> ReadReliableDeletions(rage::datBitBuffer buffer)
	{
		if (!HasPacketBits(buffer, 4)) return std::nullopt;
		const auto flags = buffer.Read<unsigned>(4);
		if (flags & 1)
		{
			if (!HasPacketBits(buffer, 32)) return std::nullopt;
			buffer.Read<std::uint32_t>(32);
		}
		for (unsigned section = 1; section <= 2; section <<= 1)
		{
			if (!(flags & section)) continue;
			if (!HasPacketBits(buffer, 5)) return std::nullopt;
			if (buffer.Read<unsigned>(5))
			{
				if (!HasPacketBits(buffer, 13)) return std::nullopt;
				const auto size = buffer.Read<unsigned>(13);
				if (!HasPacketBits(buffer, size)) return std::nullopt;
				buffer.Seek(size);
			}
		}
		std::vector<ReliableDeletionRecord> records;
		if (!(flags & 4)) return records;
		if (!HasPacketBits(buffer, 5)) return std::nullopt;
		if (!buffer.Read<unsigned>(5)) return records;
		if (!HasPacketBits(buffer, 13)) return std::nullopt;
		const auto size = buffer.Read<unsigned>(13);
		if (!HasPacketBits(buffer, size)) return std::nullopt;
		const auto end = buffer.m_BitsRead + size;
		records.reserve(size / 18);
		// A record needs 13 object bits and 5 token bits. Never attempt an
		// incomplete read: datBitBuffer leaves its cursor unchanged on failure.
		while (end - buffer.m_BitsRead >= 18)
		{
			const auto offset = buffer.m_BitsRead;
			const auto id = buffer.Read<std::uint16_t>(13);
			buffer.Read<unsigned>(5);
			if (buffer.m_BitsRead != offset + 18) return std::nullopt;
			records.push_back({id, offset});
		}
		return records;
	}
}
