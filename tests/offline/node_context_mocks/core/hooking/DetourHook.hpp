#pragma once
#include "NodeContextTest.hpp"
namespace YimMenu {template<class T> struct DetourHook {T Original(){return &NodeContextTest::Original;}}; struct BaseHook {template<auto F,class T> static T* Get(){static T hook;return &hook;}};}
