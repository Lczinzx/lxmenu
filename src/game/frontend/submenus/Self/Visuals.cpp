#include "Visuals.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu::Submenus
{
    std::shared_ptr<Category> BuildVisualsMenu()
    {
        auto menu = std::make_shared<Category>("Visão e mira");
        auto vision = std::make_shared<Group>("Visão e interface", 1);
        for (const auto id : {"lxnightvision"_J,"lxthermalvision"_J,"lxhidehud"_J,"lxhideradar"_J})
            vision->AddItem(std::make_shared<BoolCommandItem>(id));
        menu->AddItem(std::move(vision));
        auto crosshair = std::make_shared<Group>("Mira personalizada", 1);
        crosshair->AddItem(std::make_shared<BoolCommandItem>("lxcrosshair"_J));
        auto options = std::make_shared<Group>("Opções da mira", 1);
        options->AddItem(std::make_shared<BoolCommandItem>("lxcrosshairaimonly"_J));
        options->AddItem(std::make_shared<ListCommandItem>("lxcrosshairstyle"_J));
        for (const auto id : {"lxcrosshairsize"_J,"lxcrosshairgap"_J,"lxcrosshairthickness"_J})
            options->AddItem(std::make_shared<FloatCommandItem>(id));
        options->AddItem(std::make_shared<ColorCommandItem>("lxcrosshaircolor"_J));
        crosshair->AddItem(std::make_shared<ConditionalItem>("lxcrosshair"_J, std::move(options)));
        menu->AddItem(std::move(crosshair));
        return menu;
    }
}
