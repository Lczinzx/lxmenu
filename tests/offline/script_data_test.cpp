#include "ScriptDataTest.hpp"
#include <iostream>
#include <stdexcept>
#include "../../src/core/memory/Pattern.cpp"
#include "../../src/game/gta/ScriptData.cpp"
#include "../../src/game/gta/ScriptPointer.cpp"
#include "../../src/game/backend/ScriptPatches.cpp"
using namespace YimMenu;
void Check(bool value,const char* text){if(!value)throw std::runtime_error(text);std::cout<<"PASS "<<text<<'\n';}
struct Fixture
{
    std::vector<std::vector<std::uint8_t>> pages;
    std::vector<std::uint8_t*> pointers;
    rage::scrProgram program;
    Fixture(std::uint32_t size,std::uint32_t hash=1)
    {
        for(std::uint32_t offset=0;offset<size;offset+=0x4000)
            pages.emplace_back(std::min<std::uint32_t>(0x4000,size-offset),0x55);
        for(auto& page:pages)pointers.push_back(page.data());
        program.m_CodeBlocks=pointers.data();program.m_CodeSize=size;program.m_NameHash=hash;
    }
};
int main()
{
    Check(SimplePattern("").m_Bytes.empty(),"empty signature does not underflow the pattern parser reserve");
    Check(SimplePattern("AA ?").m_Bytes.size()==2&&!SimplePattern("AA ?").m_Bytes[1],"last single-byte wildcard is preserved");
    Check(SimplePattern("AA ?? BB").m_Bytes.size()==3,"existing double wildcards keep their signature length");
    Fixture f(0x8000);f.pages[0][0x3FFF]=0xAB;f.pages[1][0]=0xCD;f.pages[1][0x3FFF]=0xEF;
    std::string name="original";f.program.m_Name=name.c_str();ScriptData data(&f.program);name="changed";
    Check(std::string(data.GetName())=="original","script shadow owns its name across source program lifetime");
    Check(*ScriptData::GetCodeLocation(&data,0x7FFF)==0xEF,"exact 16KiB-multiple scripts copy their complete final page");
    std::array<std::uint8_t,2> pair{};
    Check(data.Read(0x3FFF,pair)&&pair==std::array<std::uint8_t,2>{0xAB,0xCD},"read crosses separately allocated code pages safely");
    const std::array<std::uint8_t,4> patch{1,2,3,4};
    Check(data.Write(0x3FFE,patch),"write spans a code-page boundary");
    std::array<std::uint8_t,4> read{};data.Read(0x3FFE,read);
    Check(read==patch,"page-spanning write updates all intended bytes");
    Check(f.pages[0][0x3FFF]==0xAB&&f.pages[1][0]==0xCD,"shadow writes preserve original game bytecode");
    Check(!data.Write(0x7FFF,patch)&&*ScriptData::GetCodeLocation(&data,0x7FFF)==0xEF,"out-of-range patch is refused before any partial write");
    Check(!data.Read(UINT32_MAX,pair),"invalid code offset cannot wrap into a valid read");
    Check(data.Read(data.GetSize(),std::span<std::uint8_t>{})&&data.Write(data.GetSize(),std::span<const std::uint8_t>{}),"zero-length access at the end is well defined");
    Check(!data.Read(data.GetSize(),pair),"nonempty read starting after the code is refused");
    Fixture tiny(3);tiny.pages[0]={0xAA,0xBB,0xCC};tiny.pointers[0]=tiny.pages[0].data();tiny.program.m_CodeBlocks=tiny.pointers.data();ScriptData small(&tiny.program);
    Check(ScriptData::GetCodeLocationByPattern(&small,SimplePattern("AA BB CC"))==0,"signature may match the whole code at offset zero");
    Check(ScriptData::GetCodeLocationByPattern(&small,SimplePattern("BB CC"))==1,"scanner includes the last possible signature offset");
    Check(!ScriptData::GetCodeLocationByPattern(&small,SimplePattern("AA BB CC DD")),"signature longer than code is refused without unsigned underflow");
    Check(!ScriptData::GetCodeLocationByPattern(&small,SimplePattern("")),"empty signature cannot resolve to an arbitrary code address");
    Check(!ScriptData::GetCodeLocationByPattern(nullptr,SimplePattern("AA")),"missing script data is refused");
    Check(ScriptPointer("zero","AA BB").Resolve(&small)==0,"optional pointer resolver distinguishes valid zero from a missing signature");
    Check(!ScriptPointer("absent","DE AD").Resolve(&small),"missing patch signature stays absent");
    Check(!ScriptPointer("negative","AA BB").Sub(1).Resolve(&small),"negative signature offset is refused");
    Check(!ScriptPointer("overflow","AA BB").Add(3).Resolve(&small),"offset at code end is refused");
    data.Write(0x3FFE,std::array<std::uint8_t,4>{0xA1,1,0,0});
    Check(ScriptPointer("cross","A1 01 00 00").Add(1).Rip().Resolve(&data)==1,"three-byte operand crossing pages is decoded within bounds");
    Check(!ScriptPointer("short","CC").Rip().Resolve(&small),"truncated three-byte operand is refused");
    Check(!ScriptPointer("target","AA BB CC").Rip().Resolve(&small),"three-byte target outside code is refused");

    Fixture missing(4,100);Pointers.ScriptPrograms[0]=&missing.program;
    auto noMatch=ScriptPatches::AddPatch(100,ScriptPointer("not-found","DE AD"),{0xFF});noMatch->Enable();
    ScriptPatches::OnScriptVMEnter(&missing.program);
    Check(missing.program.m_CodeBlocks[0][0]==0x55,"absent patch signature never overwrites instruction zero");
    ScriptPatches::OnScriptVMLeave(&missing.program);
    ScriptPatches::RemovePatch(noMatch);Pointers.ScriptPrograms[0]=nullptr;
    Fixture cross(0x4004,101);cross.pages[0][0x3FFE]=0x11;cross.pages[0][0x3FFF]=0x22;cross.pages[1][0]=0x33;cross.pages[1][1]=0x44;
    Pointers.ScriptPrograms[0]=&cross.program;
    auto active=ScriptPatches::AddPatch(101,ScriptPointer("cross-page","11 22 33 44"),{9,8,7,6});active->Enable();
    ScriptPatches::OnScriptVMEnter(&cross.program);
    Check(cross.program.m_CodeBlocks[0][0x3FFE]==9&&cross.program.m_CodeBlocks[0][0x3FFF]==8&&cross.program.m_CodeBlocks[1][0]==7&&cross.program.m_CodeBlocks[1][1]==6,"actual patch application uses both shadow pages");
    ScriptPatches::OnScriptVMLeave(&cross.program);active->Disable();ScriptPatches::OnScriptVMEnter(&cross.program);
    Check(cross.program.m_CodeBlocks[0][0x3FFE]==0x11&&cross.program.m_CodeBlocks[1][0]==0x33,"actual patch disable restores captured bytes across pages");
    ScriptPatches::OnScriptVMLeave(&cross.program);ScriptPatches::RemovePatch(active);Pointers.ScriptPrograms[0]=nullptr;
    Fixture cached(3,102);Pointers.ScriptPrograms[0]=&cached.program;
    ScriptPointers::CachePointer(102,Joaat("bad-cache"),2);
    auto bounded=ScriptPatches::AddPatch(102,ScriptPointer("bad-cache","55"),{1,2});bounded->Enable();
    ScriptPatches::OnScriptVMEnter(&cached.program);
    Check(cached.program.m_CodeBlocks[0][0]==1&&cached.program.m_CodeBlocks[0][1]==2&&cached.program.m_CodeBlocks[0][2]==0x55,"patch rescans current bytecode instead of trusting an out-of-date cache address");
    ScriptPatches::OnScriptVMLeave(&cached.program);ScriptPatches::RemovePatch(bounded);Pointers.ScriptPrograms[0]=nullptr;

    Fixture oldRevision(8,103);oldRevision.pages[0][1]=0xA1;oldRevision.pages[0][2]=0xB2;
    Pointers.ScriptPrograms[0]=&oldRevision.program;
    auto reloaded=ScriptPatches::AddPatch(103,ScriptPointer("revision","A1 B2"),{0x90,0x91});reloaded->Enable();
    ScriptPatches::OnScriptVMEnter(&oldRevision.program);
    Check(oldRevision.program.m_CodeBlocks[0][1]==0x90,"initial program revision receives its patch");
    ScriptPatches::OnScriptVMLeave(&oldRevision.program);
    Fixture newRevision(12,103);newRevision.pages[0][7]=0xA1;newRevision.pages[0][8]=0xB2;
    ScriptPatches::RegisterProgram(&newRevision.program);ScriptPatches::OnScriptVMEnter(&newRevision.program);
    Check(newRevision.program.m_CodeBlocks[0][1]==0x55&&newRevision.program.m_CodeBlocks[0][7]==0x90,"reloaded script rescans signature and does not reuse previous program or PC");
    ScriptPatches::OnScriptVMLeave(&newRevision.program);reloaded->Disable();ScriptPatches::OnScriptVMEnter(&newRevision.program);
    Check(newRevision.program.m_CodeBlocks[0][7]==0xA1&&newRevision.program.m_CodeBlocks[0][8]==0xB2,"disabling after reload restores the new revision original bytes");
    ScriptPatches::OnScriptVMLeave(&newRevision.program);
    ScriptPatches::UnregisterProgram(&oldRevision.program);reloaded->Enable();ScriptPatches::OnScriptVMEnter(&newRevision.program);
    Check(newRevision.program.m_CodeBlocks[0][7]==0x90,"late unload from older script object cannot delete replacement data");
    auto shadow=newRevision.program.m_CodeBlocks;
    Fixture untouched(5,900);auto untouchedOriginal=untouched.program.m_CodeBlocks;
    ScriptPatches::OnScriptVMEnter(&untouched.program);ScriptPatches::OnScriptVMLeave(&untouched.program);
    Check(untouched.program.m_CodeBlocks==untouchedOriginal&&newRevision.program.m_CodeBlocks==shadow,"nested unpatched VM leaves the outer shadow and its own bytecode intact");
    ScriptPatches::OnScriptVMEnter(&newRevision.program);ScriptPatches::OnScriptVMLeave(&newRevision.program);
    Check(newRevision.program.m_CodeBlocks==shadow,"recursive VM call of same program restores its outer shadow");
    Fixture competing(4,103);auto competingOriginal=competing.program.m_CodeBlocks;
    ScriptPatches::OnScriptVMEnter(&competing.program);
    Check(competing.program.m_CodeBlocks==competingOriginal&&newRevision.program.m_CodeBlocks[0][7]==0x90,"nested different program with same hash never frees active shadow or receives wrong revision");
    ScriptPatches::OnScriptVMLeave(&competing.program);ScriptPatches::OnScriptVMLeave(&newRevision.program);
    Check(newRevision.program.m_CodeBlocks==newRevision.pointers.data(),"outer VM restores exact original code-page table");
    reloaded->Disable();ScriptPatches::UnregisterProgram(&newRevision.program);
    newRevision.pages[0][7]=0xA2;newRevision.pages[0][8]=0xB3;
    ScriptPatches::RegisterProgram(&newRevision.program);ScriptPatches::OnScriptVMEnter(&newRevision.program);
    Check(newRevision.program.m_CodeBlocks[0][7]==0xA2,"explicit unregister invalidates stale shadow even when object and page addresses are reused");
    ScriptPatches::OnScriptVMLeave(&newRevision.program);ScriptPatches::RemovePatch(reloaded);Pointers.ScriptPrograms[0]=nullptr;

    Fixture noSignature(4,104);Pointers.ScriptPrograms[0]=&noSignature.program;
    ScriptPointers::CachePointer(104,Joaat("stale-in-bounds"),1);
    auto stale=ScriptPatches::AddPatch(104,ScriptPointer("stale-in-bounds","AA BB"),{0xFF});stale->Enable();
    ScriptPatches::OnScriptVMEnter(&noSignature.program);
    Check(noSignature.program.m_CodeBlocks[0][1]==0x55,"in-bounds disk cache cannot patch a program with a missing signature");
    ScriptPatches::OnScriptVMLeave(&noSignature.program);ScriptPatches::RemovePatch(stale);Pointers.ScriptPrograms[0]=nullptr;

    bool rejected=false;try{ScriptData invalid(nullptr);}catch(const std::invalid_argument&){rejected=true;}
    Check(rejected,"missing program is rejected without a partial allocation");
    Fixture badPage(0x4001,105);badPage.pointers[1]=nullptr;rejected=false;
    try{ScriptData invalid(&badPage.program);}catch(const std::invalid_argument&){rejected=true;}
    Check(rejected,"missing later code page rejects construction safely");
    ScriptPatches::RegisterProgram(nullptr);ScriptPatches::UnregisterProgram(nullptr);ScriptPatches::OnScriptVMEnter(nullptr);ScriptPatches::OnScriptVMLeave(nullptr);
    Check(true,"missing program lifecycle callbacks are ignored");
    Pointers.ScriptPrograms=nullptr;
    auto deferred=ScriptPatches::AddPatch(106,ScriptPointer("deferred","A1 B2"),{0xF1});deferred->Enable();
    Fixture deferredProgram(4,106);deferredProgram.pages[0][1]=0xA1;deferredProgram.pages[0][2]=0xB2;
    ScriptPatches::RegisterProgram(&deferredProgram.program);ScriptPatches::OnScriptVMEnter(&deferredProgram.program);
    Check(deferredProgram.program.m_CodeBlocks[0][1]==0xF1,"patch registration tolerates unavailable program table and applies after program becomes available");
    ScriptPatches::OnScriptVMLeave(&deferredProgram.program);ScriptPatches::RemovePatch(deferred);Pointers.ScriptPrograms=ScriptProgramsBacking.data();
}
