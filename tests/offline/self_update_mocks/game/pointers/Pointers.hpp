#pragma once
#include "SelfUpdateTest.hpp"
namespace YimMenu
{
	struct TestPointers { CPedFactory** PedFactory = &SelfUpdateTest::factoryPointer; };
	inline TestPointers Pointers;
}
