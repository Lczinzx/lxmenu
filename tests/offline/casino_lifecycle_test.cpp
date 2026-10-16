#include "CasinoTest.hpp"
#include "game/features/recovery/Casino.cpp"
using namespace YimMenu;
using namespace YimMenu::CasinoTest;
void Check(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); std::cout << "PASS " << what << '\n'; }
bool Untouched() { for (int i=3;i<=196;++i) if (stack[1357+i]) return false; return true; }
int main() { std::cout.setf(std::ios::unitbuf); try {
    auto& command = Features::_CasinoManipulateRigSlotMachines;
    Reset(); command.Tick();
    Check(stack[1360]==6 && stack[1553]==6 && stack[1366]==0 && stack[1378]==0 && stack[1379]==0 && stack[1444]==0 && stack[1509]==0, "valid casino spin preserves outcome and excluded entries");
    Reset(); stack[1675]=14; command.Tick(); Check(stack[1360]==6, "second supported spin state preserves behavior");
    Reset(); stack[1675]=7; command.Tick(); Check(Untouched(), "unrelated spin state is not modified");
    Reset(); current=nullptr; command.Tick(); command.Disable(); Check(Untouched(), "missing casino thread is safe in tick and disable");
    Reset(); thread.m_Stack=nullptr; command.Tick(); command.Disable(); Check(Untouched(), "missing casino stack is safe in tick and disable");
    Reset(); thread.m_Context.m_ThreadId=0; command.Tick(); Check(Untouched(), "uninitialized casino thread is not modified");
    Reset(); thread.m_Context.m_State=rage::scrThread::State::KILLED; command.Tick(); Check(Untouched(), "terminated casino thread is not modified");
    Reset(); g_Running=false; command.Tick(); command.Disable(); Check(Untouched(), "DLL shutdown prevents casino writes");
    Reset(); safe=false; command.Tick(); command.Disable(); Check(Untouched(), "unsafe freemode prevents casino writes");
    Reset(); host=1; onHost=[]{current=&replacement;}; command.Tick(); Check(Untouched(), "thread replacement during host request cancels tick");
    Reset(); host=1; onHost=[]{safe=false;}; command.Disable(); Check(Untouched(), "transition during host request cancels disable");
    Reset(); stack[1675]=7; command.Disable(); Check(yields<=300 && Untouched(), "disable wait is bounded without writing an invalid state");
    Reset(); stack[1675]=7; onYield=[]{current=nullptr;}; command.Disable(); Check(yields==1 && Untouched(), "thread disappearance during wait cancels immediately");
    Reset(); stack[1675]=7; onYield=[]{current=&replacement;}; command.Disable(); Check(yields==1 && Untouched(), "replacement thread during wait never receives stale reset");
    Reset(); stack[1675]=7; onYield=[]{++thread.m_Context.m_ThreadId;}; command.Disable(); Check(yields==1 && Untouched(), "reused thread object with new ID cancels reset");
    Reset(); stack[1675]=7; onYield=[]{thread.m_Stack=nullptr;}; command.Disable(); Check(yields==1 && Untouched(), "stack disappearance during wait cancels reset");
    Reset(); stack[1675]=7; onYield=[]{safe=false;}; command.Disable(); Check(yields==1 && Untouched(), "session transition during wait cancels reset");
    Reset(); stack[1675]=7; onYield=[]{g_Running=false;}; command.Disable(); Check(yields==1 && Untouched(), "DLL shutdown during wait cancels reset");
    Reset(); stack[1675]=7; onYield=[]{stack[1675]=8;}; command.Disable();
    bool restored=true; for(int i=3;i<=196;++i) if (!std::set{9,21,22,87,152}.contains(i)) restored &= stack[1357+i]>=3 && stack[1357+i]<=9;
    Check(yields==1 && restored && stack[1366]==0, "valid resumed spin preserves reset range and excluded entries");
    return 0;
} catch (const std::exception& e) {std::cerr << "FAIL " << e.what() << '\n';return 1;} }
