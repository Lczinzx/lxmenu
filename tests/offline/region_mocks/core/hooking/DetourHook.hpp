#pragma once
namespace YimMenu {
inline int FallbackPool(){return 0;}
template<typename T> struct DetourHook{T Original(){return &FallbackPool;}};
struct BaseHook{template<auto F,typename T> static T* Get(){static T hook;return &hook;}};
}
