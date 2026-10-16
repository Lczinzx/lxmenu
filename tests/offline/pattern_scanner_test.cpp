#include "ScannerTest.hpp"
#include "core/memory/PatternScanner.cpp"
#include <cstring>
using namespace YimMenu;
void Check(bool value,const char* label){if(!value)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
struct Memory {
 std::uint8_t* bytes;std::size_t page;
 Memory(){SYSTEM_INFO info{};GetSystemInfo(&info);page=info.dwPageSize;bytes=static_cast<std::uint8_t*>(VirtualAlloc(nullptr,page*3,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));if(!bytes)throw std::runtime_error("VirtualAlloc");}
 ~Memory(){VirtualFree(bytes,0,MEM_RELEASE);}
};
int main(){try{
 Memory memory;auto* bytes=memory.bytes;
 Module module{reinterpret_cast<std::uintptr_t>(bytes),64,128};
 Pattern<"AA ? CC"> pattern("test");
 const auto key=pattern.Hash().Update(module.Size()).GetHash();
 for(bool manual:{false,true}) {
  ModuleMgr.manual=manual;PatternCache::offsets.clear();std::memset(bytes,0,128);
  auto mark=[&](int p){bytes[p]=0xAA;bytes[p+1]=0x55;bytes[p+2]=0xCC;};
  auto run=[&](PatternCachePolicy policy=PatternCachePolicy::Validate){std::uintptr_t found=0;int calls=0;PatternScanner scanner(&module,policy);scanner.Add(pattern,[&](PointerCalculator p){found=p.As<std::uintptr_t>();++calls;});const bool result=scanner.Scan();return std::tuple{result,found,calls};};
  mark(4);auto [ok,found,calls]=run();
  Check(ok&&found==module.Base()+4&&calls==1&&PatternCache::offsets.at(key)==4,"fresh production scan resolves and caches one callback");
  bytes[5]=0x99;std::tie(ok,found,calls)=run();
  Check(ok&&found==module.Base()+4&&calls==1,"valid cached wildcard lookup retains address and callback count");
  std::memset(bytes,0,128);mark(20);std::tie(ok,found,calls)=run();
  Check(ok&&found==module.Base()+20&&calls==1&&PatternCache::offsets.at(key)==20,"stale cached bytes are rescanned and repaired before callback");
  for(int offset:{-1,127,128,std::numeric_limits<int>::max()}) {
   PatternCache::offsets[key]=offset;std::tie(ok,found,calls)=run();
   Check(ok&&found==module.Base()+20&&calls==1,"invalid cache never passes an invalid address to callback");
  }
  mark(80);PatternCache::offsets[key]=80;std::tie(ok,found,calls)=run();
  Check(ok&&found==module.Base()+80&&calls==1,"valid cached image address beyond SizeOfCode is preserved");
  const auto oldReads=PatternCache::reads.load(),oldUpdates=PatternCache::updates.load();
  std::tie(ok,found,calls)=run(PatternCachePolicy::Bypass);
  Check(ok&&found==module.Base()+20&&calls==1&&PatternCache::offsets.at(key)==80,"runtime bypass searches current bytes without replacing startup cache");
  Check(PatternCache::reads==oldReads&&PatternCache::updates==oldUpdates,"runtime bypass does not read or write persistent cache");
  PatternCache::initialized=false;std::tie(ok,found,calls)=run();PatternCache::initialized=true;
  Check(ok&&found==module.Base()+20&&calls==1,"uninitialized cache preserves normal search");
  std::memset(bytes,0,128);PatternCache::offsets[key]=4;std::tie(ok,found,calls)=run();
  Check(!ok&&calls==0,"missing current signature fails without callback on stale address");
 }
 ModuleMgr.manual=true;PatternCache::offsets.clear();
 Module wide{module.Base(),memory.page*2,memory.page*3};auto wideKey=pattern.Hash().Update(wide.Size()).GetHash();
 bytes[20]=0xAA;bytes[21]=0x22;bytes[22]=0xCC;DWORD old=0;
 Check(VirtualProtect(bytes+memory.page,memory.page,PAGE_NOACCESS,&old)!=0,"test creates unreadable page using real Windows protection");
 PatternCache::offsets[wideKey]=static_cast<int>(memory.page+4);std::uintptr_t found=0;int calls=0;
 PatternScanner guarded(&wide);guarded.Add(pattern,[&](PointerCalculator p){found=p.As<std::uintptr_t>();++calls;});
 Check(guarded.Scan()&&found==module.Base()+20&&calls==1,"unreadable cached page is rejected without access violation");
 bytes[20]=0;PatternCache::offsets[wideKey]=static_cast<int>(memory.page+4);calls=0;
 Check(!guarded.Scan()&&calls==0,"fallback safely skips unreadable region when no signature remains");
 VirtualProtect(bytes+memory.page,memory.page,PAGE_READWRITE,&old);
 bytes[memory.page-1]=0xAA;bytes[memory.page]=0x22;bytes[memory.page+1]=0xCC;
 VirtualProtect(bytes+memory.page,memory.page,PAGE_READONLY,&old);
 PatternCache::offsets[wideKey]=static_cast<int>(memory.page-1);calls=0;
 Check(guarded.Scan()&&found==module.Base()+memory.page-1&&calls==1,"cached signature spanning differently protected readable regions remains valid");
 PatternCache::offsets.clear();calls=0;
 Check(guarded.Scan()&&found==module.Base()+memory.page-1&&calls==1,"normal scan supports readable region boundary crossing");
 Module invalid{module.Base(),129,128};PatternScanner invalidScanner(&invalid);invalidScanner.Add(pattern,[](auto){throw std::runtime_error("invalid module callback");});
 Check(!invalidScanner.Scan(),"inconsistent image and code sizes reject before memory access");
 Module overflow{std::numeric_limits<std::uintptr_t>::max()-4,4,16};PatternScanner overflowScanner(&overflow);overflowScanner.Add(pattern,[](auto){throw std::runtime_error("overflow callback");});
 Check(!overflowScanner.Scan(),"image address overflow is rejected before memory access");
 PatternScanner absent(nullptr);Check(!absent.Scan(),"missing module is rejected");
 Check(std::any_of(ScannerTest::logs.begin(),ScannerTest::logs.end(),[](const auto& l){return l.find("reason=bytes_mismatch")!=std::string::npos;}),"rejected cache reports a concrete diagnostic reason");
 return 0;
 }catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
