#pragma once
#include <Windows.h>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <iostream>
#include <stdexcept>
#include <thread>
namespace rage {struct netObject{int id;}; struct datBitBuffer{};}
class CProjectBaseSyncDataNode{};
namespace YimMenu {
using SyncNodeId=int;
class Player {public: int id=-1; Player(std::nullptr_t=nullptr){} explicit Player(std::uint8_t i):id(i){} };
namespace Nodes {inline bool IsInitialized(){return true;} inline const SyncNodeId& Find(std::uint64_t){static SyncNodeId id=1; return id;}}
namespace NodeContextTest {
using Fn=bool(*)(void*,int,int,rage::netObject*,rage::datBitBuffer*,int,void*,std::uint8_t,void*);
inline std::function<bool(void*,int,int,rage::netObject*,rage::datBitBuffer*,int,void*,std::uint8_t,void*)> original;
inline bool Original(void* t,int y,int f,rage::netObject* o,rage::datBitBuffer* b,int u,void* a,std::uint8_t p,void* z){return original(t,y,f,o,b,u,a,p,z);}
}
}
