#pragma once
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
struct ImVec2 { float x = 0, y = 0; ImVec2() = default; ImVec2(float a, float b) : x(a), y(b) {} };
struct ImVec4 { float x = 0, y = 0, z = 0, w = 0; };
inline constexpr int ImGuiWindowFlags_NoDecoration=1, ImGuiWindowFlags_NoResize=2, ImGuiWindowFlags_NoCollapse=4,
    ImGuiWindowFlags_Modal=8, ImGuiWindowFlags_AlwaysAutoResize=16, ImGuiCond_Always=1, ImGuiMouseButton_Left=0, ImGuiCol_Text=0;
namespace ImGui
{
	inline std::string click;
	inline std::vector<std::string> selectableNames, text;
	inline std::vector<int> idStack, selectableIds;
	inline bool modal = false;
	struct IO { ImVec2 DisplaySize{1920,1080}; };
	struct Style { ImVec2 ItemSpacing{8,8}; };
	inline IO& GetIO() { static IO io; return io; }
	inline Style& GetStyle() { static Style style; return style; }
	inline bool Button(const char* label) { if (click != label) return false; click.clear(); return true; }
	inline bool SmallButton(const char* label) { return Button(label); }
	inline void Text(const char* format, ...)
	{
		char buffer[1024]{}; va_list args; va_start(args, format); std::vsnprintf(buffer, sizeof(buffer), format, args); va_end(args); text.emplace_back(buffer);
	}
	inline void SameLine() {} inline void Spacing() {} inline void SetClipboardText(const char*) {}
	inline void SetNextWindowPos(ImVec2, int=0, ImVec2={}) {} inline void SetNextWindowSize(ImVec2) {}
	inline ImVec2 GetWindowPos() { return {10,10}; } inline ImVec2 GetWindowSize() { return {500,500}; }
	inline bool Begin(const char*, bool*, int) { return true; } inline void End() {}
	inline bool BeginCombo(const char*, const char*) { return true; } inline void EndCombo() {}
	inline void PushID(int id) { idStack.push_back(id); } inline void PopID() { idStack.pop_back(); }
	inline bool Selectable(const char* name, bool)
	{
		selectableNames.emplace_back(name); selectableIds.push_back(idStack.empty() ? -1 : idStack.back()); return Button(name);
	}
	inline void PushStyleColor(int, ImVec4) {} inline void PopStyleColor() {}
	inline bool IsItemHovered() { return false; } inline bool IsWindowHovered() { return true; }
	inline bool IsAnyItemHovered() { return false; } inline bool IsMouseClicked(int) { return false; }
	inline void SetTooltip(const char*, ...) {} inline void OpenPopup(const char*) { modal = true; }
	inline bool BeginPopupModal(const char*, bool*, int) { return modal; } inline void EndPopup() {}
	inline void CloseCurrentPopup() { modal = false; }
}
