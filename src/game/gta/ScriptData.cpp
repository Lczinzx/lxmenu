#include "ScriptData.hpp"
#include "types/script/scrProgram.hpp"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace YimMenu
{
	ScriptData::ScriptData(rage::scrProgram* program)
	{
		if (!program || !program->m_CodeBlocks || !program->GetFullCodeSize())
			throw std::invalid_argument("Script bytecode is unavailable");
		m_Size = program->GetFullCodeSize();
		m_Pages = static_cast<std::uint32_t>((static_cast<std::uint64_t>(m_Size) + 0x3FFF) >> 14);
		m_Name = program->m_Name ? program->m_Name : "unknown";
		auto pages = std::make_unique<std::uint8_t*[]>(m_Pages);
		std::vector<std::unique_ptr<std::uint8_t[]>> owned;
		owned.reserve(m_Pages);
		for (std::uint32_t i = 0; i < m_Pages; ++i)
		{
			if (!program->GetCodePage(i)) throw std::invalid_argument("Script bytecode page is unavailable");
			const auto length = std::min<std::uint32_t>(0x4000, m_Size - i * 0x4000);
			auto page = std::make_unique<std::uint8_t[]>(length);
			std::memcpy(page.get(), program->GetCodePage(i), length);
			pages[i] = page.get(); owned.push_back(std::move(page));
		}
		m_Data = pages.release();
		for (auto& page : owned) page.release();
	}

	ScriptData::~ScriptData()
	{
		for (auto i = 0u; i < m_Pages; i++)
		{
			delete[] m_Data[i];
		}

		delete[] m_Data;
		m_Data = nullptr;
		m_Name.clear();
	}

	bool ScriptData::Read(std::uint32_t offset, std::span<std::uint8_t> output) const
	{
		if (offset > m_Size || output.size() > m_Size - offset) return false;
		std::size_t copied = 0;
		while (copied < output.size())
		{
			const auto count = std::min<std::size_t>(output.size() - copied, 0x4000 - (offset & 0x3FFF));
			std::memcpy(output.data() + copied, m_Data[offset >> 14] + (offset & 0x3FFF), count);
			offset += static_cast<std::uint32_t>(count); copied += count;
		}
		return true;
	}

	bool ScriptData::Write(std::uint32_t offset, std::span<const std::uint8_t> input)
	{
		if (offset > m_Size || input.size() > m_Size - offset) return false;
		std::size_t copied = 0;
		while (copied < input.size())
		{
			const auto count = std::min<std::size_t>(input.size() - copied, 0x4000 - (offset & 0x3FFF));
			std::memcpy(m_Data[offset >> 14] + (offset & 0x3FFF), input.data() + copied, count);
			offset += static_cast<std::uint32_t>(count); copied += count;
		}
		return true;
	}

	std::uint8_t* ScriptData::GetCodeLocation(ScriptData* data, std::uint32_t idx)
	{
		return &data->GetData()[idx >> 14][idx & 0x3FFF];
	}

	std::optional<std::uint32_t> ScriptData::GetCodeLocationByPattern(ScriptData* data, const SimplePattern& pattern)
	{
		if (!data || pattern.m_Bytes.empty() || pattern.m_Bytes.size() > data->GetSize()) return std::nullopt;
		const auto last = data->GetSize() - pattern.m_Bytes.size();
		for (std::size_t i = 0; i <= last; i++)
		{
			for (uint32_t j = 0; j < pattern.m_Bytes.size(); j++)
			{
				if (pattern.m_Bytes[j].has_value())
				{
					const auto loc = static_cast<std::uint32_t>(i + j);
					if (pattern.m_Bytes[j] != *GetCodeLocation(data, loc))
						goto incorrect;
				}
			}

			return i;
		incorrect:
			continue;
		}

		return std::nullopt;
	}
}
