#pragma once
#include "core/util/Joaat.hpp"
#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
using BOOL=int;
constexpr BOOL TRUE=1, FALSE=0;
using SCR_HASH=std::int64_t;
using SCR_INT=std::int64_t;
#define SCR_SIZEOF(type) (sizeof(type)/8)
namespace rage {
struct scrNativeCallContext {
    std::array<std::uintptr_t,8> args{}; std::uintptr_t result=0;
    template<class T> T GetArg(int n) {if constexpr(std::is_pointer_v<T>) return reinterpret_cast<T>(args[n]);else return static_cast<T>(args[n]);}
    template<class T> void SetReturnValue(T value) {result=static_cast<std::uintptr_t>(value);}
};
struct netCatalogBaseItem {YimMenu::joaat_t m_Hash=0;int m_StatValue=0,m_Price=0;};
struct Catalog {std::vector<netCatalogBaseItem> items;template<class F> void ForEachItem(F f){for(auto& item:items)f(item);}};
}
namespace YimMenu {
struct BoolCommand {bool enabled=false;BoolCommand(std::string,std::string,std::string){} virtual void OnEnable(){} bool GetState(){return enabled;} void SetState(bool value){enabled=value;} };
enum class NativeIndex {NET_GAMESERVER_BASKET_START,NET_GAMESERVER_BASKET_ADD_ITEM,USE_FAKE_MP_CASH,CHANGE_FAKE_MP_CASH};
struct NativeHooks {static constexpr int ALL_SCRIPTS=0;template<class F> static void AddHook(int,NativeIndex,F){} };
inline struct {rage::Catalog* NetCatalog=nullptr;} Pointers;
namespace ShoppingTest {
struct Entry {std::array<std::int64_t,4> data;int quantity;};
inline std::vector<Entry> calls;
inline bool starts=true,accepts=true;
inline int startCalls=0,nullCalls=0;
inline NativeIndex dispatch;
inline BOOL Add(void* ptr,int quantity){if(!ptr){++nullCalls;return FALSE;}Entry entry{};std::memcpy(entry.data.data(),ptr,32);entry.quantity=quantity;calls.push_back(entry);return accepts;}
inline void Original(rage::scrNativeCallContext* ctx){if(dispatch==NativeIndex::NET_GAMESERVER_BASKET_START){++startCalls;ctx->SetReturnValue(starts);}else ctx->SetReturnValue(Add(ctx->GetArg<void*>(0),ctx->GetArg<int>(1)));}
inline void Reset(){calls.clear();starts=accepts=true;startCalls=nullCalls=0;Pointers.NetCatalog=nullptr;}
}
struct NativeInvoker {static auto GetNativeHandler(NativeIndex index){ShoppingTest::dispatch=index;return &ShoppingTest::Original;} };
}
namespace NETSHOPPING {inline BOOL NET_GAMESERVER_BASKET_ADD_ITEM(void* item,int qty){return YimMenu::ShoppingTest::Add(item,qty);} }
namespace HUD {inline void USE_FAKE_MP_CASH(BOOL){} inline void CHANGE_FAKE_MP_CASH(int,int){} }
