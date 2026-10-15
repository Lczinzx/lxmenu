#include "core/commands/Command.hpp"
#include "core/commands/Vector3Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/LocalTeleport.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
    static Vector3Command coordinates{"lxtpcoordinates", "Coordenadas de destino", "Posição X, Y e Z para teletransportar o personagem ou seu veículo."};
    class CoordinateTeleport : public Command
    {
        using Command::Command;
        void OnCall() override
        {
            auto ped = Self::GetPed();
            const auto pos = coordinates.GetState();
            if (!ped || NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()
                || !TeleportHistory::Point{pos.x,pos.y,pos.z,0}.Valid())
            {
                Notifications::Show("Teletransporte", "Personagem indisponível, transição ativa ou coordenadas inválidas.", NotificationType::Warning);
                return;
            }
            Entity entity = ped;
            if (auto vehicle = ped.GetVehicle()) entity = vehicle;
            if (!entity.HasControl() || ENTITY::IS_ENTITY_DEAD(ped.GetHandle(), false))
            {
                Notifications::Show("Teletransporte", "Personagem indisponível ou veículo sem controle local.", NotificationType::Warning);
                return;
            }
            STREAMING::REQUEST_COLLISION_AT_COORD(pos.x,pos.y,pos.z);
            ped.TeleportTo(pos);
        }
    };
    static CoordinateTeleport coordinateTeleport{"lxtpapplycoordinates", "Ir para as coordenadas", "Teletransporta para as coordenadas informadas; não ajusta automaticamente a altura."};

    class CaptureCoordinates : public Command
    {
        using Command::Command;
        void OnCall() override
        {
            auto ped = Self::GetPed();
            if (!ped) return;
            coordinates.SetState(ped.GetPosition());
        }
    };
    static CaptureCoordinates captureCoordinates{"lxtpcapturecoordinates", "Capturar posição atual", "Preenche as coordenadas com a posição do seu personagem."};

    class UndoTeleport : public Command
    {
        using Command::Command;
        void OnCall() override
        {
            if (!LocalTeleport::Undo()) Notifications::Show("Teletransporte", "Sem posição válida para desfazer neste personagem e veículo.", NotificationType::Warning);
        }
    };
    static UndoTeleport undoTeleport{"lxtpundo", "Desfazer teletransporte", "Retorna até 20 posições. Trocar de personagem, veículo ou sessão invalida o histórico."};

    class RepeatTeleport : public Command
    {
        using Command::Command;
        void OnCall() override
        {
            if (!LocalTeleport::Repeat()) Notifications::Show("Teletransporte", "Nenhum destino anterior válido neste contexto.", NotificationType::Warning);
        }
    };
    static RepeatTeleport repeatTeleport{"lxtprepeat", "Repetir último destino", "Volta ao último destino de teletransporte confirmado neste contexto."};

    class ClearTeleportHistory : public Command
    {
        using Command::Command;
        void OnCall() override { LocalTeleport::Clear(); }
    };
    static ClearTeleportHistory clearTeleportHistory{"lxtpclearhistory", "Limpar histórico de posições", "Descarta as posições anteriores e o último destino."};
}
