#include "Performance.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu::Submenus
{
    std::shared_ptr<Category> BuildVehiclePerformanceMenu()
    {
        auto menu = std::make_shared<Category>("Desempenho do veículo");
        auto torque = std::make_shared<Group>("Torque por quadro", 1);
        torque->AddItem(std::make_shared<BoolCommandItem>("lxvehicletorque"_J));
        auto options = std::make_shared<Group>("Opções de torque", 1);
        options->AddItem(std::make_shared<IntCommandItem>("lxvehicletorquepercent"_J));
        options->AddItem(std::make_shared<BoolCommandItem>("lxvehicletorqueacceleratoronly"_J));
        torque->AddItem(std::make_shared<ConditionalItem>("lxvehicletorque"_J, std::move(options)));
        menu->AddItem(std::move(torque));
        menu->AddItem(std::make_shared<ImGuiItem>([] {
            ImGui::TextWrapped("%s", "Carros, motos e quadriciclos com motor ligado. Exige motorista e controle local. 100% usa o torque normal do jogo.");
            ImGui::TextWrapped("O ajuste atua por quadro e para ao desativar, sair do banco do motorista ou perder controle. Não é um editor completo de handling nem altera a velocidade máxima.");
        }));
        return menu;
    }
}
