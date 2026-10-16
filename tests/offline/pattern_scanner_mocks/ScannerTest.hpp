#pragma once
#define NOMINMAX
#include <Windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <format>
#include <functional>
#include <iostream>
#include <limits>
#include <mutex>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "core/memory/PatternHash.hpp"
namespace ScannerTest {
inline std::mutex logMutex;
inline std::vector<std::string> logs;
template<class... Args> void Log(std::format_string<Args...> format,Args&&... args)
{std::lock_guard lock(logMutex);logs.push_back(std::format(format,std::forward<Args>(args)...));}
struct Silent {template<class T> Silent& operator<<(const T&){return *this;}};
}
#define LOGF(level, ...) ScannerTest::Log(__VA_ARGS__)
#define LOG(level) ScannerTest::Silent()
#define HEX(value) (value)
namespace YimMenu {
class Module {
public:
 std::uintptr_t base,codeSize,imageSize;
 std::uintptr_t Base()const{return base;}
 std::uintptr_t Size()const{return codeSize;}
 std::uintptr_t End()const{return base+codeSize;}
 std::uintptr_t ImageSize()const{return imageSize;}
 bool Valid()const{return base&&codeSize;}
};
struct ScannerModuleMgr {bool manual=false;bool IsManualMapped()const{return manual;}};
inline ScannerModuleMgr ModuleMgr;
struct PatternCache {
 static inline std::mutex mutex;
 static inline std::unordered_map<std::uint64_t,int> offsets;
 static inline std::atomic<int> reads=0,updates=0;
 static inline bool initialized=true;
 static bool IsInitialized(){return initialized;}
 static std::optional<int> GetCachedOffset(PatternHash key){++reads;std::lock_guard lock(mutex);auto it=offsets.find(key.GetHash());return it==offsets.end()?std::nullopt:std::optional{it->second};}
 static void UpdateCachedOffset(PatternHash key,int offset){++updates;std::lock_guard lock(mutex);offsets[key.GetHash()]=offset;}
};
}
