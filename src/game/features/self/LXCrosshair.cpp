#include "LXCrosshair.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu
{
    namespace
    {
        ListCommand style{"lxcrosshairstyle", "Formato da mira", "Escolhe cruz, ponto ou círculo.", {{0,"Cruz"},{1,"Ponto"},{2,"Círculo"}}, 0};
        FloatCommand size{"lxcrosshairsize", "Tamanho da mira", "Comprimento ou raio em pixels.", 2.f, 40.f, 8.f};
        FloatCommand gap{"lxcrosshairgap", "Espaço central", "Distância entre o centro e os braços da cruz.", 0.f, 25.f, 3.f};
        FloatCommand thickness{"lxcrosshairthickness", "Espessura da mira", "Espessura do traço em pixels.", 1.f, 6.f, 2.f};
        ColorCommand color{"lxcrosshaircolor", "Cor da mira", "Cor e transparência da mira personalizada.", {1.f,.15f,.2f,1.f}};
        BoolCommand aimingOnly{"lxcrosshairaimonly", "Mostrar apenas ao mirar", "Oculta a mira personalizada quando você não está mirando.", true};
        std::atomic<bool> visible{false};
        class Crosshair : public LoopedCommand
        {
            using LoopedCommand::LoopedCommand;
            void OnTick() override
            {
                auto ped = Self::GetPed();
                visible = ped && (!aimingOnly.GetState() || PLAYER::IS_PLAYER_FREE_AIMING(ped.GetPlayer()));
            }
            void OnDisable() override { visible = false; }
        };
        Crosshair enabled{"lxcrosshair", "Mira personalizada", "Desenha uma mira configurável no centro da tela."};
    }
    void DrawLXCrosshair()
    {
        if (!visible) return;
        const auto display = ImGui::GetIO().DisplaySize;
        if (display.x <= 0 || display.y <= 0) return;
        auto* draw = ImGui::GetForegroundDrawList();
        const ImVec2 center(display.x * .5f, display.y * .5f);
        const float length = size.GetState(), space = gap.GetState(), width = thickness.GetState();
        const auto foreground = ImGui::ColorConvertFloat4ToU32(color.GetState());
        const auto outline = IM_COL32(0, 0, 0, static_cast<int>(std::clamp(color.GetState().w,0.f,1.f)*210));
        if (style.GetState() == 1)
        {
            draw->AddCircleFilled(center, width + 1.f, outline);
            draw->AddCircleFilled(center, width, foreground);
        }
        else if (style.GetState() == 2)
        {
            draw->AddCircle(center, length, outline, 40, width + 2.f);
            draw->AddCircle(center, length, foreground, 40, width);
        }
        else
        {
            const ImVec2 directions[] = {{1,0},{-1,0},{0,1},{0,-1}};
            for (const auto& direction : directions)
            {
                const ImVec2 from(center.x + direction.x * space, center.y + direction.y * space);
                const ImVec2 to(center.x + direction.x * (space + length), center.y + direction.y * (space + length));
                draw->AddLine(from, to, outline, width + 2.f);
                draw->AddLine(from, to, foreground, width);
            }
        }
    }
}
