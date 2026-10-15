#pragma once
#include "JoinTestState.hpp"
namespace YimMenu{struct ScriptGlobal{ScriptGlobal(int){}bool CanAccess(){return JoinTest::globalAvailable;}template<typename T>T As(){return reinterpret_cast<T>(&JoinTest::mode);}};}
