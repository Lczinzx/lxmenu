#pragma once
#include <algorithm>
#include <string_view>

namespace YimMenu::Network
{
	template<std::size_t N>
	bool CopyAccountName(char (&target)[N], std::string_view name)
	{
		static_assert(N > 0);
		if (name.empty() || name.size() >= N || name.find('\0') != std::string_view::npos)
			return false;
		std::fill_n(target, N, '\0');
		std::copy(name.begin(), name.end(), target);
		return true;
	}
}
