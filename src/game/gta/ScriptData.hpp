#pragma once
#include "core/memory/Pattern.hpp"
#include <span>
#include <string>

namespace rage
{
	class scrProgram;
}

namespace YimMenu
{
	class ScriptData
	{
		std::uint8_t** m_Data;
		std::uint32_t m_Pages;
		std::uint32_t m_Size;
		std::string m_Name;

	public:
		inline std::uint8_t** GetData() const
		{
			return m_Data;
		}

		inline std::uint32_t GetSize() const
		{
			return m_Size;
		}

		inline const char* GetName() const
		{
			return m_Name.c_str();
		}

		ScriptData(rage::scrProgram* program);
		ScriptData(const ScriptData&) = delete;
		ScriptData& operator=(const ScriptData&) = delete;
		~ScriptData();
		bool Read(std::uint32_t offset, std::span<std::uint8_t> output) const;
		bool Write(std::uint32_t offset, std::span<const std::uint8_t> input);

		static uint8_t* GetCodeLocation(ScriptData* data, std::uint32_t idx);
		static std::optional<uint32_t> GetCodeLocationByPattern(ScriptData* data, const SimplePattern& pattern);
	};
}
