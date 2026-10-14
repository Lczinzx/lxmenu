#include "core/commands/IntCommand.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "game/backend/MoneyPickupPlan.hpp"
#include "game/gta/Natives.hpp"
#include "core/frontend/Notifications.hpp"

namespace YimMenu::Features
{
    static IntCommand _MoneyRainTotal{"lxmoneyraintotal", "Valor total solicitado", "Total de dinheiro solicitado por acionamento. O credito online nao foi validado", 1, 50000, 1000};
    static IntCommand _MoneyRainCount{"lxmoneyraincount", "Quantidade de pacotes", "Numero de pacotes de dinheiro. Pode aumentar para respeitar o limite por pacote", 1, 25, 5};

    class MoneyRain : public PlayerCommand
    {
        using PlayerCommand::PlayerCommand;
        void OnCall(Player target) override
        {
            if (!NETWORK::NETWORK_IS_SESSION_STARTED() || !target.IsValid())
            {
                Notifications::Show("Dinheiro", "Selecione um jogador conectado em uma sessao online.", NotificationType::Warning);
                return;
            }
            auto ped = target.GetPed();
            if (!ped)
            {
                Notifications::Show("Dinheiro", "O personagem do jogador precisa estar carregado e proximo.", NotificationType::Warning);
                return;
            }
            static std::chrono::steady_clock::time_point nextRequest{};
            const auto now = std::chrono::steady_clock::now();
            if (now < nextRequest) return;
            const auto position = ped.GetPosition();
            if (!RequestMoneyPickups(_MoneyRainTotal.GetState(), _MoneyRainCount.GetState(), position.x, position.y, position.z,
                [](float x, float y, float z, int total, int count) {
                    OBJECT::CREATE_MONEY_PICKUPS(x, y, z, total, count, 0);
                })) return;
            nextRequest = now + std::chrono::seconds(1);
            Notifications::Show("Dinheiro", "Pedido de pacotes enviado. O credito na conta do jogador nao esta confirmado.", NotificationType::Warning);
        }
    };
    static MoneyRain _MoneyRain{"lxmoneyrain", "Chuva de dinheiro (experimental)", "Solicita pacotes acima do jogador selecionado. Criacao, sincronizacao e credito precisam de teste no GTA Enhanced", 0, false};
}
