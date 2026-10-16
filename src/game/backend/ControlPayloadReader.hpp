#pragma once
#include "types/rage/datBitBuffer.hpp"
#include <array>
#include <limits>
#include <optional>

namespace YimMenu
{
	struct ControlPayload
	{
		std::array<char, 1028> data{};
		unsigned length = 0;
		bool fromClient = false;
	};

	inline bool HasControlPayloadBits(const rage::datBitBuffer& buffer, unsigned bits)
	{
		if (!buffer.IsReadBuffer() || buffer.IsSizeCalculator() || !buffer.m_Data
		    || buffer.m_BitsRead > buffer.m_MaxBit || bits > buffer.m_MaxBit - buffer.m_BitsRead)
			return false;

		// The real bit-buffer reader converts the combined bit offset to int.
		// Check the entire requested range without wrapping either addition.
		constexpr auto maxOffset = static_cast<unsigned>(std::numeric_limits<int>::max());
		return buffer.m_BitOffset <= maxOffset && buffer.m_BitsRead <= maxOffset - buffer.m_BitOffset
		    && bits <= maxOffset - buffer.m_BitOffset - buffer.m_BitsRead;
	}

	// Inspect a copy: neither the received frame nor its caller's cursor changes.
	inline std::optional<ControlPayload> ReadControlPayload(rage::datBitBuffer buffer)
	{
		constexpr unsigned headerBits = 11 + 1 + 4;
		if (!HasControlPayloadBits(buffer, headerBits)) return std::nullopt;

		ControlPayload result;
		result.length = buffer.Read<unsigned>(11);
		result.fromClient = buffer.Read<bool>(1);
		buffer.Seek(4); // Relative padding skip, matching the existing receiver.

		// The caller must forward this direction immediately to the original
		// receiver. Its body is deliberately not copied or interpreted here.
		if (result.fromClient) return result;

		if (result.length > result.data.size()
		    || !HasControlPayloadBits(buffer, result.length * 8))
			return std::nullopt;

		// Preserve the previous zero-filled result for an empty body.
		if (result.length != 0)
			buffer.ReadArrayBytes(result.data.data(), static_cast<int>(result.length));
		return result;
	}
}
