#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/gta/Network.hpp"

namespace YimMenu::Features
{
    class CancelPendingJoin : public Command
    {
        using Command::Command;
        void OnCall() override
        {
            Network::CancelPendingJoinRequests();
            Notifications::Show("Entrada na sessão", "Alvos pendentes descartados. Consultas terminarão sem novo despacho; transições já iniciadas pelo GTA podem continuar.");
        }
    };
    static CancelPendingJoin _CancelPendingJoin{"lxcancelpendingjoin", "Cancelar pedidos de entrada",
        "Descarta alvos e resultados pendentes do menu. Consultas já iniciadas são aguardadas antes de liberar seus dados; não desfaz uma transição que o GTA já iniciou."};
}
