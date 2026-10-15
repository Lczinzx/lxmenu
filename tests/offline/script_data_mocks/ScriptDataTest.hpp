#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>
#include "core/util/Joaat.hpp"
#include "core/memory/Pattern.hpp"
struct QuietLog { template<typename T> QuietLog& operator<<(const T&) {return *this;} };
#define LOG(...) QuietLog()
#define HEX(value) (value)
namespace rage
{
    class scrProgram
    {
    public:
        std::uint8_t** m_CodeBlocks{};
	    std::uint32_t m_CodeSize{},m_NameHash{},m_Hash{};
        const char* m_Name="test";
        std::uint32_t GetNumCodePages() const {return (m_CodeSize+0x3FFF)>>14;}
        std::uint32_t GetCodePageSize(std::uint32_t page) const {return page==GetNumCodePages()-1?(m_CodeSize&0x3FFF):0x4000;}
        std::uint32_t GetFullCodeSize() const {return m_CodeSize;}
        std::uint8_t* GetCodePage(std::uint32_t page) const {return m_CodeBlocks[page];}
        std::uint8_t* GetCodeAddress(std::uint32_t offset) const {return offset<m_CodeSize?&m_CodeBlocks[offset>>14][offset&0x3FFF]:nullptr;}
    };
}
namespace YimMenu
{
    namespace Scripts { inline std::optional<std::uint32_t> GetCodeLocationByPattern(rage::scrProgram*, SimplePattern){return std::nullopt;} }
    struct ScriptPointers
    {
        inline static std::unordered_map<std::uint64_t,std::uint32_t> values;
        static std::uint32_t GetPointer(joaat_t hash,joaat_t name){return values[(std::uint64_t(hash)<<32)|name];}
        static void CachePointer(joaat_t hash,joaat_t name,std::uint32_t pc){values[(std::uint64_t(hash)<<32)|name]=pc;}
    };
    inline std::array<rage::scrProgram*,176> ScriptProgramsBacking{};
    inline struct { rage::scrProgram** ScriptPrograms=ScriptProgramsBacking.data(); } Pointers;
}
