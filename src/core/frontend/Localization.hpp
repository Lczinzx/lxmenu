#pragma once
#include <string>
#include <string_view>

namespace YimMenu::Localization
{
	// Only presentation text is localized; command names and configuration keys stay stable.
	std::string Translate(std::string_view text);
	const char* Text(const char* text);
}
