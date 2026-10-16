#pragma once
#include "common.hpp"
namespace YimMenu {
template<class F> struct DetourHook { F Original() {return &HttpTest::Original;} };
struct BaseHook { template<auto F, class T> static T* Get() {static T hook; return &hook;} };
}
