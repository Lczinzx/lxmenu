#pragma once
#include "SelfUpdateTest.hpp"
namespace YimMenu
{
	struct Entity
	{
		void* pointer = nullptr;
		int handle = 0;
		Entity(void* value) : pointer(value) {}
		Entity(int value) : handle(value) {}
		Entity(void* value, int id) : pointer(value), handle(id) {}
		bool IsValid() const { return pointer || handle; }
		int GetHandle() const { return handle; }
	};
}
