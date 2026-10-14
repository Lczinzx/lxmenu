#include "Localization.hpp"
#include <unordered_map>

namespace YimMenu::Localization
{
	static const auto& Dictionary()
	{
		static const std::unordered_map<std::string_view, std::string_view> translations = {
#include "LocalizationData.inc"
		};
		return translations;
	}

	std::string Translate(std::string_view text)
	{
		if (const auto it = Dictionary().find(text); it != Dictionary().end())
			return std::string(it->second);
		// Generated style labels keep configuration keys intact while translating their display.
		for (const auto suffix : {std::string_view(" Horizontal"), std::string_view(" Vertical")})
		{
			if (text.ends_with(suffix))
				return Translate(text.substr(0, text.size() - suffix.size())) + std::string(suffix == " Horizontal" ? " horizontal" : " vertical");
		}
		for (const auto prefix : {std::string_view("Adjust "), std::string_view("Edit color for ")})
		{
			if (text.starts_with(prefix))
				return std::string(prefix == "Adjust " ? "Ajustar " : "Editar cor de ") + Translate(text.substr(prefix.size()));
		}
		return std::string(text);
	}

	const char* Text(const char* text)
	{
		if (!text) return text;
		if (const auto it = Dictionary().find(text); it != Dictionary().end())
			return it->second.data();
		return text;
	}
}
