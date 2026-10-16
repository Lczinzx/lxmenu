#include "NativeHooksTest.hpp"
#include "game/backend/NativeHooks.cpp"
#include "game/hooks/Script/InitNativeTables.cpp"
namespace YimMenu {
ScriptPatches::ScriptPatches()=default;
ScriptPatches::~ScriptPatches()=default;
void ScriptPatches::RegisterProgramImpl(rage::scrProgram*){++NativeHooksTest::patchRegistrations;}
void ScriptPatches::UnregisterProgramImpl(rage::scrProgram*){++NativeHooksTest::patchUnregistrations;}
}
using namespace YimMenu;
using namespace YimMenu::NativeHooksTest;
void Check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
struct Fixture {
    std::array<void*,9> vtable{};
    std::array<rage::scrNativeHandler,3> entries{OriginalFirst,OriginalSecond,OriginalFirst};
    std::uint8_t* page=nullptr;
    rage::scrProgram program;
    Fixture(){vtable[6]=reinterpret_cast<void*>(&OriginalDtor);program.vtable=vtable.data();program.m_CodeBlocks=&page;program.m_NativeCount=2;program.m_NativeEntrypoints=entries.data();}
};
int main(){std::cout.setf(std::ios::unitbuf);try{
    NativeHooks::AddHook(1,NativeIndex::First,&Replacement);
    NativeHooks::AddHook(NativeHooks::ALL_SCRIPTS,NativeIndex::First,&GlobalReplacement);
    Fixture f;
    NativeHooks::RegisterProgram(&f.program);
    Check(f.entries[0]==Replacement&&f.entries[1]==OriginalSecond,"specific hook priority and unrelated native are preserved");
    NativeHooks::RegisterProgram(&f.program);
    Check(f.entries[0]==Replacement,"repeat registration keeps existing hooks");
    std::array<rage::scrNativeHandler,3> fresh{OriginalFirst,OriginalSecond,OriginalSecond};
    onInit=[&](auto* p){Check(f.entries[0]==OriginalFirst,"old native table is restored before game initialization");p->m_NativeEntrypoints=fresh.data();p->m_NativeCount=3;};
    Hooks::Script::InitNativeTables(&f.program);
    Check(initializations==1&&fresh[0]==Replacement,"reinitialized script receives hooks on new table");
    Check(fresh[1]==OriginalSecond&&fresh[2]==OriginalSecond,"reinitialized table preserves unrelated entries");
    NativeHooks::UnregisterProgram(&f.program);
    Check(fresh[0]==OriginalFirst&&f.program.vtable==f.vtable.data(),"unregister restores current table and virtual table");
    NativeHooks::UnregisterProgram(&f.program);
    Check(fresh[0]==OriginalFirst,"repeat unregister is harmless");
    f.program.m_NativeEntrypoints=f.entries.data();f.program.m_NativeCount=2;
    NativeHooks::RegisterProgram(&f.program);f.entries[0]=ForeignReplacement;
    NativeHooks::UnregisterProgram(&f.program);
    Check(f.entries[0]==ForeignReplacement,"cleanup preserves native replaced by another owner");
    f.entries[0]=OriginalFirst;NativeHooks::RegisterProgram(&f.program);
    fresh={ForeignReplacement,OriginalSecond,OriginalSecond};f.program.m_NativeEntrypoints=fresh.data();f.program.m_NativeCount=3;
    NativeHooks::UnregisterProgram(&f.program);
    Check(fresh[0]==ForeignReplacement&&fresh[2]==OriginalSecond,"cleanup never copies old snapshot into replacement table");
    f.entries[0]=OriginalFirst;f.program.m_NativeEntrypoints=f.entries.data();f.program.m_NativeCount=2;NativeHooks::RegisterProgram(&f.program);
    f.program.m_NativeCount=3;f.entries[2]=ForeignReplacement;NativeHooks::UnregisterProgram(&f.program);
    Check(f.entries[2]==ForeignReplacement,"changed native count cannot cause snapshot overread");
    f.entries[0]=OriginalFirst;f.program.m_NativeCount=2;NativeHooks::RegisterProgram(&f.program);
    auto destructor=reinterpret_cast<void(*)(rage::scrProgram*,bool)>(f.program.vtable[6]);destructor(&f.program,true);
    Check(destructions==1&&freed&&f.entries[0]==OriginalFirst&&patchUnregistrations==1,"program destruction restores handlers and invokes original once");
    NativeHooks::RegisterProgram(&f.program);NativeHooks::Destroy();NativeHooks::Destroy();
    Check(f.entries[0]==OriginalFirst&&f.program.vtable==f.vtable.data(),"repeated destroy is idempotent");
    NativeHooks::RegisterProgram(nullptr);NativeHooks::UnregisterProgram(nullptr);
    Check(true,"missing program is ignored safely");
    f.program.m_NativeEntrypoints=nullptr;f.program.m_NativeCount=2;NativeHooks::RegisterProgram(&f.program);
    Check(f.program.vtable==f.vtable.data(),"missing native storage is not hooked");
    f.program.m_NativeCount=0;NativeHooks::RegisterProgram(&f.program);NativeHooks::Destroy();
    Check(f.program.vtable==f.vtable.data(),"zero-native script handles registration and cleanup");
    onInit={};Hooks::Script::InitNativeTables(nullptr);
    Check(initializations==2,"null initializer input is delegated without DLL dereference");
    Pointers.ScriptPrograms=nullptr;NativeHooks::RunScript();Pointers.ScriptPrograms=programs.data();
    Check(true,"startup with no program list is harmless");
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';std::cerr.flush();std::_Exit(1);}}
