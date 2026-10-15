#include "core/commands/Commands.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
    namespace
    {
        enum class VisionMode { None, Night, Thermal };

        // Callbacks and ticks run on the script thread. The original pair belongs
        // to the whole override, rather than to either mutually exclusive toggle.
        struct VisionOverride
        {
            VisionMode owner = VisionMode::None;
            bool originalNight = false;
            bool originalThermal = false;

            void Apply(VisionMode mode)
            {
                if (mode == VisionMode::Night)
                {
                    GRAPHICS::SET_SEETHROUGH(false);
                    GRAPHICS::SET_NIGHTVISION(true);
                }
                else if (mode == VisionMode::Thermal)
                {
                    GRAPHICS::SET_NIGHTVISION(false);
                    GRAPHICS::SET_SEETHROUGH(true);
                }
            }

            void Enable(VisionMode mode)
            {
                if (owner == VisionMode::None)
                {
                    originalNight = GRAPHICS::GET_USINGNIGHTVISION();
                    originalThermal = GRAPHICS::GET_USINGSEETHROUGH();
                }
                owner = mode;
                Apply(mode);
            }

            void Disable(VisionMode mode)
            {
                // A delayed disable from the previous toggle must not undo the
                // mode which has already taken ownership of the shared effect.
                if (owner != mode) return;
                GRAPHICS::SET_NIGHTVISION(false);
                GRAPHICS::SET_SEETHROUGH(false);
                GRAPHICS::SET_NIGHTVISION(originalNight);
                GRAPHICS::SET_SEETHROUGH(originalThermal);
                owner = VisionMode::None;
            }
        };

        VisionOverride g_VisionOverride;

        class VisionCommand : public LoopedCommand
        {
            VisionMode m_Mode;
            joaat_t m_Other;

            void OnEnable() override
            {
                g_VisionOverride.Enable(m_Mode);
                if (auto* other = Commands::GetCommand<BoolCommand>(m_Other))
                    other->SetState(false);
            }
            void OnTick() override
            {
                if (g_VisionOverride.owner == m_Mode) g_VisionOverride.Apply(m_Mode);
            }
            void OnDisable() override { g_VisionOverride.Disable(m_Mode); }

        public:
            VisionCommand(std::string name, std::string label, std::string description, VisionMode mode, joaat_t other)
                : LoopedCommand(std::move(name), std::move(label), std::move(description)), m_Mode(mode), m_Other(other) {}
        };

        class HideInterfaceCommand : public LoopedCommand
        {
            bool m_Radar;
            bool m_OriginalVisible = false;
            bool m_Captured = false;

            void Display(bool visible)
            {
                if (m_Radar) HUD::DISPLAY_RADAR(visible);
                else HUD::DISPLAY_HUD(visible);
            }
            void OnEnable() override
            {
                m_OriginalVisible = !(m_Radar ? HUD::IS_RADAR_HIDDEN() : HUD::IS_HUD_HIDDEN());
                m_Captured = true;
                Display(false);
            }
            void OnTick() override { Display(false); }
            void OnDisable() override
            {
                if (!m_Captured) return;
                Display(m_OriginalVisible);
                m_Captured = false;
            }

        public:
            HideInterfaceCommand(std::string name, std::string label, std::string description, bool radar)
                : LoopedCommand(std::move(name), std::move(label), std::move(description)), m_Radar(radar) {}
        };
    }

    static VisionCommand _LXNightVision{"lxnightvision", "Visão noturna", "Ativa a visão noturna local e desliga a visão térmica do menu. Ao desativar, restaura a visão anterior.", VisionMode::Night, "lxthermalvision"_J};
    static VisionCommand _LXThermalVision{"lxthermalvision", "Visão térmica", "Ativa a visão térmica local e desliga a visão noturna do menu. Ao desativar, restaura a visão anterior.", VisionMode::Thermal, "lxnightvision"_J};
    static HideInterfaceCommand _LXHideHud{"lxhidehud", "Ocultar HUD", "Oculta a interface do jogo. Ao desativar, restaura a visibilidade anterior do HUD.", false};
    static HideInterfaceCommand _LXHideRadar{"lxhideradar", "Ocultar radar", "Oculta o minimapa. Ao desativar, restaura a visibilidade anterior do radar.", true};
}
