#pragma once
#include <algorithm>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <string>

namespace YimMenu::RandomEventsSafety
{
	inline constexpr int EventCount = 24;
	inline bool ValidEvent(int event) { return event >= 0 && event < EventCount; }
	inline std::optional<int> Milliseconds(int value, bool minutes)
	{
		const auto result = static_cast<std::int64_t>(value) * (minutes ? 60000 : 1);
		if (result < 0 || result > std::numeric_limits<int>::max()) return std::nullopt;
		return static_cast<int>(result);
	}
	inline std::optional<int> LastVariation(int count)
	{
		if (count <= 0) return std::nullopt;
		return count - 1;
	}
	inline bool ContainsLocalRange(std::uintptr_t stack, std::uint32_t slots, std::uintptr_t data, std::size_t size)
	{
		if (!stack || data < stack) return false;
		if constexpr (sizeof(std::uintptr_t) <= sizeof(slots))
			if (slots > std::numeric_limits<std::uintptr_t>::max() / 8) return false;
		const auto bytes = static_cast<std::uintptr_t>(slots) * 8;
		const auto offset = data - stack;
		return offset % 8 == 0 && offset <= bytes && size <= bytes - offset;
	}
	inline std::string Remaining(int duration, std::uint32_t now, std::uint32_t start, bool initialized)
	{
		if (!initialized) return "N/D";
		const auto elapsed = now - start; // Preserve the game's 32-bit timer wrap.
		const auto seconds = std::max<std::int64_t>(0, static_cast<std::int64_t>(duration) - elapsed) / 1000;
		if (seconds < 3600) return std::format("{:02}:{:02}", seconds / 60, seconds % 60);
		return std::format("{:02}:{:02}:{:02}", seconds / 3600, seconds / 60 % 60, seconds % 60);
	}
}
