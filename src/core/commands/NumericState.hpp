#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <array>
#include <nlohmann/json.hpp>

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

	// Decode the entire value before changing any component of a command.
	template<std::size_t N>
	std::optional<std::array<float, N>> ReadCommandComponents(const nlohmann::json& value,
	    const std::array<const char*, N>& keys, bool allowArray = false)
	{
		if (!value.is_object() && !(allowArray && value.is_array() && value.size() == N))
			return std::nullopt;
		std::array<float, N> result{};
		for (std::size_t i = 0; i < N; ++i)
		{
			if (value.is_object() && !value.contains(keys[i])) return std::nullopt;
			const nlohmann::json& component = value.is_object() ? value.at(keys[i]) : value.at(i);
			if (!component.is_number()) return std::nullopt;
			const auto decoded = ReadCommandFloat(component.get<double>(), std::nullopt, std::nullopt);
			if (!decoded) return std::nullopt;
			result[i] = *decoded;
		}
		return result;
	}
}
