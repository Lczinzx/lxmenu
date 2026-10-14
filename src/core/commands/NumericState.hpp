#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace YimMenu
{
	template<typename T>
	T ClampCommandValue(T value, std::optional<T> minimum, std::optional<T> maximum)
	{
		if (minimum) value = std::max(value, *minimum);
		if (maximum) value = std::min(value, *maximum);
		return value;
	}

	inline std::optional<int> ReadCommandInteger(double value, std::optional<int> minimum, std::optional<int> maximum)
	{
		if (!std::isfinite(value)) return std::nullopt;
		value = std::clamp(value, static_cast<double>(std::numeric_limits<int>::min()), static_cast<double>(std::numeric_limits<int>::max()));
		return ClampCommandValue(static_cast<int>(value), minimum, maximum);
	}

	inline std::optional<float> ReadCommandFloat(double value, std::optional<float> minimum, std::optional<float> maximum)
	{
		if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max()) return std::nullopt;
		return ClampCommandValue(static_cast<float>(value), minimum, maximum);
	}
}
