#pragma once
#include "JoinTestState.hpp"
#ifndef TRUE
#define TRUE 1
#endif
enum class NativeIndex{NETWORK_SESSION_HOST};
namespace YimMenu {
struct NativeHooks{static void AddHook(unsigned,NativeIndex,std::function<void(rage::scrNativeCallContext*)> h){JoinTest::handler=std::move(h);}};
struct NativeInvoker{static void Original(rage::scrNativeCallContext* c){++JoinTest::originalCalls;c->SetReturnValue(0);}static auto GetNativeHandler(NativeIndex){return &Original;}};
}
