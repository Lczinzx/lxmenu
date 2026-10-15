#pragma once
#include "ScriptDispatchState.hpp"
namespace YimMenu{class ScriptPointer{
 std::string name;
 public:ScriptPointer(std::string n,const char*):name(std::move(n)){}
 std::string GetName()const{return name;}
 ScriptPointer Scan(rage::scrProgram*){++DispatchTest::scans;return *this;}
 template<typename T>T As(){return static_cast<T>(DispatchTest::scannedAddress);}
};}
