#pragma once
#include "Outfit.hpp"
#include <nlohmann/json.hpp>
#include <charconv>
#include <limits>

namespace YimMenu::Outfit
{
	inline bool ValidOutfitName(std::string_view name, bool allowEmpty = false)
	{
		if (name.empty()) return allowEmpty;
		if (name == "." || name.find("..") != name.npos || name.back() == '.' || name.back() == ' ') return false;
		for (const unsigned char c : name)
			if (c < 32 || std::string_view("/\\:*?\"<>|").find(c) != std::string_view::npos) return false;
		auto stem = std::string(name.substr(0, name.find('.')));
		for (auto& c : stem) if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
		if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL") return false;
		if (stem.size() == 4 && (stem.starts_with("COM") || stem.starts_with("LPT")) && stem[3] >= '1' && stem[3] <= '9') return false;
		return true;
	}

	inline std::string OutfitSaveFolder(std::string_view current, std::string_view created, bool newFolder)
	{
		return std::string(newFolder ? created : current);
	}

	inline bool ReadOutfitInt(const nlohmann::json& value, int& out)
	{
		if (!value.is_number_integer()) return false;
		if (value.is_number_unsigned())
		{
			const auto n = value.get<std::uint64_t>();
			if (n > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) return false;
			out = static_cast<int>(n);
		}
		else
		{
			const auto n = value.get<std::int64_t>();
			if (n < std::numeric_limits<int>::min() || n > std::numeric_limits<int>::max()) return false;
			out = static_cast<int>(n);
		}
		return true;
	}

	inline bool DecodeOutfit(const nlohmann::json& document, std::uint32_t& model, OutfitComponents& components, OutfitProps& props)
	{
		if (!document.is_object() || !document.contains("model") || !document["model"].is_number_integer()) return false;
		const auto& rawModel = document["model"];
		if (rawModel.is_number_integer() && !rawModel.is_number_unsigned() && rawModel.get<std::int64_t>() < 0) return false;
		const auto m = rawModel.get<std::uint64_t>();
		if (m > std::numeric_limits<std::uint32_t>::max()) return false;
		model = static_cast<std::uint32_t>(m);
		components.items.clear(); props.items.clear();
		for (const auto section : {"components", "props"})
		{
			if (!document.contains(section)) continue;
			const auto& entries = document[section];
			if (!entries.is_object()) return false;
			const bool isProp = std::string_view(section) == "props";
			for (const auto& [key, entry] : entries.items())
			{
				int id{};
				const auto result = std::from_chars(key.data(), key.data() + key.size(), id);
				if (result.ec != std::errc{} || result.ptr != key.data() + key.size()) return false;
				if (isProp ? !(id == 0 || id == 1 || id == 2 || id == 6 || id == 7) : id < 0 || id > 11) return false;
				if (!entry.is_object() || !entry.contains("drawable_id") || !entry.contains("texture_id")) return false;
				ComponentData item;
				if (!ReadOutfitInt(entry["drawable_id"], item.drawable_id) || !ReadOutfitInt(entry["texture_id"], item.texture_id)) return false;
				if (item.drawable_id < (isProp ? -1 : 0) || item.texture_id < (isProp && item.drawable_id == -1 ? -1 : 0)) return false;
				if (entry.contains("palette_var") && !entry["palette_var"].is_null())
					if (!ReadOutfitInt(entry["palette_var"], item.palette_var) || item.palette_var < -1 || item.palette_var > 3) return false;
				(isProp ? props.items : components.items)[id] = item;
			}
		}
		return !components.items.empty() || !props.items.empty();
	}
}
