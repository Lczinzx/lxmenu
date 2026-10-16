#pragma once
#include "core/util/Joaat.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <set>
#include <string>
#include <stdexcept>
#include <cstring>
#include <iostream>
inline bool g_Running = true;
namespace rage {
struct scrThread {
    enum class State { IDLE, RUNNING, KILLED, PAUSED };
    struct Context { std::uint32_t m_ThreadId = 1; State m_State = State::RUNNING; } m_Context;
    void* m_Stack = nullptr;
};
}
namespace YimMenu {
namespace CasinoTest {
inline std::array<std::uintptr_t, 2000> stack{};
inline rage::scrThread thread, replacement;
inline rage::scrThread* current = &thread;
inline bool safe = true, running = true;
inline int host = 0, self = 0, hostCalls = 0, yields = 0;
inline std::function<void()> onYield, onHost;
inline void Reset() {
    stack.fill(0); thread = {}; thread.m_Stack = stack.data(); replacement = thread;
    replacement.m_Context.m_ThreadId = 2; current = &thread;
    safe = running = g_Running = true; host = self = hostCalls = yields = 0;
    onYield = onHost = {}; stack[1675] = 8;
}
}
struct LoopedCommand {
    LoopedCommand(std::string, std::string, std::string) {}
    virtual ~LoopedCommand() = default;
    virtual void OnTick() {}
    virtual void OnDisable() {}
    void Tick() { OnTick(); }
    void Disable() { OnDisable(); }
};
struct Player {int id; int GetId() {return id;} };
namespace Self { inline Player GetPlayer() {return {CasinoTest::self};} }
namespace Scripts {
inline bool SafeToModifyFreemodeBroadcastGlobals() {return CasinoTest::safe;}
inline rage::scrThread* FindScriptThread(joaat_t) {return CasinoTest::current;}
inline void ForceScriptHost(rage::scrThread* t) {
    if (!t) throw std::runtime_error("null script passed to host request");
    ++CasinoTest::hostCalls; if (CasinoTest::onHost) CasinoTest::onHost();
}
}
struct ScriptMgr { static void Yield() {
    ++CasinoTest::yields; if (CasinoTest::yields > 301) throw std::runtime_error("unbounded casino wait");
    if (CasinoTest::onYield) CasinoTest::onYield();
} };
struct ScriptLocal {
    rage::scrThread* thread; std::size_t index;
    ScriptLocal(joaat_t, std::size_t i):thread(CasinoTest::current),index(i) {}
    ScriptLocal(rage::scrThread* t, std::size_t i):thread(t),index(i) {}
    template<class T> T As() {
        if (!thread || !thread->m_Stack) throw std::runtime_error("invalid casino script stack");
        return reinterpret_cast<T>(static_cast<std::uintptr_t*>(thread->m_Stack) + index);
    }
};
}
namespace SCRIPT { inline int GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH(YimMenu::joaat_t) {return YimMenu::CasinoTest::running;} }
namespace NETWORK { inline YimMenu::Player NETWORK_GET_HOST_OF_SCRIPT(const char*, int, int) {return {YimMenu::CasinoTest::host};} }
