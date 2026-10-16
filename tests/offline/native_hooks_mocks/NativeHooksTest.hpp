#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <stdexcept>
#include "core/util/Joaat.hpp"
inline bool g_Running=true;
#define LOGF(...) ((void)0)
#define LOG(level) std::cerr
enum class NativeIndex { First, Second };
namespace rage {struct scrNativeCallContext{};using scrNativeHandler=void(*)(scrNativeCallContext*);
struct scrProgram {
    void** vtable=nullptr;
    std::uint8_t** m_CodeBlocks=nullptr;std::uint32_t m_CodeSize=1,m_Hash=1,m_NameHash=1,m_NativeCount=0;
    scrNativeHandler* m_NativeEntrypoints=nullptr;const char* m_Name="test";
    scrNativeHandler* GetAddressOfNativeEntrypoint(scrNativeHandler original){for(unsigned i=0;i<m_NativeCount;++i)if(m_NativeEntrypoints[i]==original)return m_NativeEntrypoints+i;return nullptr;}
};}
namespace YimMenu {
namespace NativeHooksTest {
inline std::array<rage::scrProgram*,176> programs{};
inline std::function<void(rage::scrProgram*)> onInit;
inline int initializations=0,destructions=0,patchRegistrations=0,patchUnregistrations=0;
inline bool freed=false;
inline volatile int handlerTrace=0;
inline void OriginalFirst(rage::scrNativeCallContext*){handlerTrace=1;}
inline void OriginalSecond(rage::scrNativeCallContext*){handlerTrace=2;}
inline void Replacement(rage::scrNativeCallContext*){handlerTrace=3;}
inline void GlobalReplacement(rage::scrNativeCallContext*){handlerTrace=4;}
inline void ForeignReplacement(rage::scrNativeCallContext*){handlerTrace=5;}
inline void OriginalInit(rage::scrProgram* p){++initializations;if(onInit)onInit(p);}
inline void OriginalDtor(rage::scrProgram*,bool release){++destructions;freed=release;}
}
inline struct {rage::scrProgram** ScriptPrograms=NativeHooksTest::programs.data();} Pointers;
struct NativeInvoker {static rage::scrNativeHandler GetNativeHandler(NativeIndex i){return i==NativeIndex::First?&NativeHooksTest::OriginalFirst:&NativeHooksTest::OriginalSecond;}};
}
