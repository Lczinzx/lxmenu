#include "PatternScanner.hpp"

#include "core/memory/Module.hpp"
#include "core/memory/ModuleMgr.hpp"
#include "core/backend/PatternCache.hpp"

#include <future>
#include <limits>
#include <Windows.h>

namespace YimMenu
{
	PatternScanner::PatternScanner(const Module* module, PatternCachePolicy cachePolicy) :
	    m_Module(module),
	    m_CachePolicy(cachePolicy),
	    m_Patterns()
	{
	}

	struct ReadWindow { std::uintptr_t end; bool readable; };
	static ReadWindow QueryReadWindow(std::uintptr_t cursor)
	{
		MEMORY_BASIC_INFORMATION region{};
		if (!VirtualQuery(reinterpret_cast<const void*>(cursor), &region, sizeof(region))) return {};
		const auto base = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
		if (region.RegionSize > std::numeric_limits<std::uintptr_t>::max() - base
		    || base + region.RegionSize <= cursor) return {};
		const auto protection = region.Protect & 0xFF;
		const bool readable = region.State == MEM_COMMIT && !(region.Protect & (PAGE_GUARD | PAGE_NOACCESS))
		    && (protection == PAGE_READONLY || protection == PAGE_READWRITE || protection == PAGE_WRITECOPY
		        || protection == PAGE_EXECUTE_READ || protection == PAGE_EXECUTE_READWRITE
		        || protection == PAGE_EXECUTE_WRITECOPY);
		return {base + region.RegionSize, readable};
	}
	static bool SpanReadable(std::uintptr_t start, std::uintptr_t end)
	{
		for (auto cursor = start; cursor < end;)
		{
			const auto window = QueryReadWindow(cursor);
			if (!window.readable) return false;
			cursor = window.end;
		}
		return true;
	}

	// A cached signature may be outside the legacy SizeOfCode search window,
	// but must be wholly inside the mapped PE image and readable right now.
	static const char* CachedPatternFailure(const Module* module,
	    std::span<const std::optional<std::uint8_t>> signature, int offset)
	{
		if (offset < 0) return "negative_offset";
		const auto position = static_cast<std::uintptr_t>(offset);
		const auto imageSize = module->ImageSize();
		if (!imageSize || position > imageSize || signature.size() > imageSize - position
		    || imageSize > std::numeric_limits<std::uintptr_t>::max() - module->Base())
			return "outside_image";
		const auto start = module->Base() + position;
		const auto end = start + signature.size();
		if (!SpanReadable(start, end)) return "unreadable";
		const auto* bytes = reinterpret_cast<const std::uint8_t*>(start);
		for (std::size_t i = 0; i < signature.size(); ++i)
			if (signature[i] && bytes[i] != *signature[i]) return "bytes_mismatch";
		return nullptr;
	}

	bool PatternScanner::Scan()
	{
		if (!m_Module || !m_Module->Valid() || !m_Module->ImageSize()
		    || m_Module->Size() > m_Module->ImageSize()
		    || m_Module->ImageSize() > std::numeric_limits<std::uintptr_t>::max() - m_Module->Base())
			return false;

		bool scanSuccess = true;

		if (!ModuleMgr.IsManualMapped())
		{
			std::vector<std::future<bool>> jobs;
			for (const auto& [pattern, func] : m_Patterns)
			{
				jobs.emplace_back(std::async(&PatternScanner::ScanInternal, this, pattern, func));
			}

			for (auto& job : jobs)
			{
				job.wait();

				if (scanSuccess)
					scanSuccess = job.get();
			}
		}
		else
		{
			// spawning threads seems to throw STATUS_THREADPOOL_FREE_LIBRARY_ON_COMPLETION_FAILED when manual mapping
			for (const auto& [pattern, func] : m_Patterns)
				scanSuccess = scanSuccess && PatternScanner::ScanInternal(pattern, func);
		}

		return scanSuccess;
	}

	bool PatternScanner::ScanInternal(const IPattern* pattern, PatternFunc func) const
	{
		const auto signature = pattern->Signature();
		if (signature.empty()) return false;

		const bool useCache = m_CachePolicy == PatternCachePolicy::Validate && PatternCache::IsInitialized();
		if (useCache)
		{
			auto offset = PatternCache::GetCachedOffset(pattern->Hash().Update(m_Module->Size()));
			if (offset.has_value())
			{
				if (const auto* failure = CachedPatternFailure(m_Module, signature, *offset))
					LOGF(WARNING, "[lxmenu cache] Rejected pattern [{}] reason={} offset={}; rescanning", pattern->Name(), failure, *offset);
				else
				{
					LOGF(INFO, "Using cached pattern [{}] : [{:X}] [Hash(): {:X}] [Validated: true]", pattern->Name(), m_Module->Base() + offset.value(), pattern->Hash().Update(m_Module->Size()).m_Hash);
					std::invoke(func, m_Module->Base() + offset.value());
					return true;
				}
			}
		}

		ReadWindow window{};
		for (auto i = m_Module->Base(); i < m_Module->End(); ++i)
		{
			if (signature.size() > m_Module->End() - i)
				break;
			if (i >= window.end) window = QueryReadWindow(i);
			if (!window.end) break;
			if (!window.readable)
			{
				if (window.end >= m_Module->End()) break;
				i = window.end - 1;
				continue;
			}
			if (signature.size() > window.end - i && !SpanReadable(i, i + signature.size())) continue;

			const auto instruction = reinterpret_cast<std::uint8_t*>(i);
			bool found = true;
			for (std::size_t instructionIdx = 0; instructionIdx < signature.size(); ++instructionIdx)
			{
				if (signature[instructionIdx] && signature[instructionIdx].value() != instruction[instructionIdx])
				{
					found = false;
				}
			}

			if (found)
			{
				LOG(INFO) << "Found pattern [" << pattern->Name() << "] : [" << HEX(i) << "]";

				std::invoke(func, i);

				if (useCache)
				{
					PatternCache::UpdateCachedOffset(pattern->Hash().Update(m_Module->Size()), i - m_Module->Base());
				}

				return true;
			}
		}

		LOG(WARNING) << "Failed to find pattern [" << pattern->Name() << "]";
		return false;
	}
}
