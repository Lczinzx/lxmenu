#include "Survival.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu::Submenus
{
    std::shared_ptr<Category> BuildSurvivalMenu()
    {
        auto menu = std::make_shared<Category>("Sobrevivência");
        auto heal = std::make_shared<Group>("Cura automática", 1);
        heal->AddItem(std::make_shared<BoolCommandItem>("lxautoheal"_J));
        auto healOptions = std::make_shared<Group>("Opções de cura", 1);
        healOptions->AddItem(std::make_shared<ListCommandItem>("lxautohealmode"_J));
        for (const auto id : {"lxautohealtrigger"_J, "lxautohealtarget"_J, "lxautohealpoints"_J, "lxautohealinterval"_J, "lxautohealcooldown"_J})
            healOptions->AddItem(std::make_shared<IntCommandItem>(id));
        healOptions->AddItem(std::make_shared<BoolCommandItem>("lxautohealarmor"_J));
        heal->AddItem(std::make_shared<ConditionalItem>("lxautoheal"_J, std::move(healOptions)));
        menu->AddItem(std::move(heal));
        auto armor = std::make_shared<Group>("Colete automático", 1);
        armor->AddItem(std::make_shared<BoolCommandItem>("lxautoarmor"_J));
        // These settings are also used by the optional instant-heal refill.
        for (const auto id : {"lxautoarmortrigger"_J, "lxautoarmortarget"_J, "lxautoarmorcooldown"_J})
            armor->AddItem(std::make_shared<IntCommandItem>(id));
        menu->AddItem(std::move(armor));
        return menu;
    }
}
