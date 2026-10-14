#pragma once
#include <functional>
#include <vector>
namespace YimMenu { struct FiberPool {
inline static std::vector<std::function<void()>> jobs;
static void Push(std::function<void()> job){jobs.push_back(std::move(job));}
static void RunNext(){auto job=std::move(jobs.back());jobs.pop_back();job();}
}; }
