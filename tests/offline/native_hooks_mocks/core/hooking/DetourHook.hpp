#pragma once
#include "NativeHooksTest.hpp"
namespace YimMenu {
template<class T> struct DetourHook {T Original(){return &NativeHooksTest::OriginalInit;}};
struct BaseHook {template<auto F,class T> static T* Get(){static T hook;return &hook;}};
}
