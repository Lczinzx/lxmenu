#pragma once
#include "NativeHooksTest.hpp"
namespace YimMenu {
// The game's virtual-table interception is simulated; handler snapshots,
// lifecycle registration and cleanup are the production implementation.
class VMTHook {
    void*** address;void** original;std::array<void*,9> entries{};bool enabled=false;
public:
    template<class T> VMTHook(std::string_view,T* program,int count):address(reinterpret_cast<void***>(program)),original(*address){std::memcpy(entries.data(),original,count*sizeof(void*));}
    ~VMTHook(){Disable();}
    void Hook(unsigned n,void* p){entries[n]=p;}
    void Enable(){if(!enabled){*address=entries.data();enabled=true;}}
    void Disable(){if(enabled){*address=original;enabled=false;}}
};
}
