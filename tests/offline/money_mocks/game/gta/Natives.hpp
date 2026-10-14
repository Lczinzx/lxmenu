#pragma once
#include "game/commands/PlayerCommand.hpp"
namespace NETWORK {inline bool NETWORK_IS_SESSION_STARTED(){return YimMenu::MoneyTest::session;}}
namespace OBJECT {inline void CREATE_MONEY_PICKUPS(float x,float y,float z,int total,int count,unsigned model){using namespace YimMenu::MoneyTest;++calls;YimMenu::MoneyTest::x=x;YimMenu::MoneyTest::y=y;YimMenu::MoneyTest::z=z;YimMenu::MoneyTest::total=total;YimMenu::MoneyTest::count=count;}}
