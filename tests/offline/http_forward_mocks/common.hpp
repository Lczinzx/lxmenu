#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#define LOG(level) std::cerr
namespace HttpTest { inline void* forwarded=nullptr; inline int calls=0; inline void Original(void* request) {forwarded=request; ++calls;} }
