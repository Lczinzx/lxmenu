#pragma once
#include <imgui.h>
#include <algorithm>

namespace YimMenu::CompactUI
{
    inline thread_local unsigned depth = 0;
    inline bool Active() { return depth != 0; }
    struct Scope
    {
        Scope() { ++depth; }
        ~Scope() { --depth; }
        Scope(const Scope&) = delete;
    };
    // Presentation only: command IDs, state changes and callbacks remain in
    // their original widgets. Each row stays within its enclosing item ID.
    class Row
    {
        bool open = false, labelHovered = false, labelClicked = false;
        const char* label;
    public:
        explicit Row(const char* text, float width = 142.f) : label(text)
        {
            if (!Active()) return;
            ImGui::PushID(text);
            open = ImGui::BeginTable("##compactRow", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings);
            if (!open) { ImGui::PopID(); return; }
            const float available = ImGui::GetContentRegionAvail().x;
            ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthFixed, std::min(width, std::max(24.f, available * .42f)));
            ImGui::TableNextRow(ImGuiTableRowFlags_None, 42.f);
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextWrapped("%s", text);
            labelHovered = ImGui::IsItemHovered();
            labelClicked = ImGui::IsItemClicked();
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1.f);
        }
        ~Row() { if (open) { ImGui::EndTable(); ImGui::PopID(); } }
        bool Open() const { return open; }
        const char* Label() const { return open ? "##value" : label; }
        bool LabelHovered() const { return labelHovered; }
        bool LabelClicked() const { return labelClicked; }
        Row(const Row&) = delete;
    };
}
