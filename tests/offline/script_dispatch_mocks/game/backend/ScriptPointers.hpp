#pragma once
#include "ScriptDispatchState.hpp"
namespace YimMenu{struct ScriptPointers{static std::uint32_t GetPointer(unsigned,unsigned){return DispatchTest::cachedAddress;}static void CachePointer(unsigned,unsigned,std::uint32_t value){DispatchTest::cachedAddress=value;}};}
