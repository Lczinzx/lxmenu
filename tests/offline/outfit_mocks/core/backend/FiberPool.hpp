#pragma once
#include <functional>
namespace YimMenu { struct FiberPool { static void Push(std::function<void()> job){job();} }; }
