#include "Self.hpp"

#include "core/util/Joaat.hpp"
#include "game/frontend/items/Items.hpp"
#include "Self/OutfitEditor.hpp"
#include "Self/Weapons.hpp"
#include "Self/Visuals.hpp"
#include "Self/Animations.hpp"
#include "Self/WeaponWorkshop.hpp"
#include "Self/Survival.hpp"

namespace YimMenu::Submenus
{
	Self::Self() :
		#define ICON_FA_USER "\xef\x80\x87"
	    Submenu::Submenu("Self", ICON_FA_USER)
	{
		auto main = std::make_shared<Category>("Main");
		auto globalsGroup = std::make_shared<Group>("Geral");
		auto movementGroup = std::make_shared<Group>("Movimento");
		auto toolsGroup = std::make_shared<Group>("Ferramentas", 2);
		auto specialAbilityGroup = std::make_shared<Group>("Habilidade especial");
		auto wantedGroup = std::make_shared<Group>("Procurado");

		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("godmode"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("invis"_J));
		globalsGroup->AddItem(std::make_shared<ConditionalItem>("invis"_J, std::make_shared<BoolCommandItem>("localvis"_J)));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("otr"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("noragdoll"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("noidlekick"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("unlimitedoxygen"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("formatmoney"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("mobileradio"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("keepplayerclean"_J));
		globalsGroup->AddItem(std::make_shared<BoolCommandItem>("disablecriticalhits"_J));

		toolsGroup->AddItem(std::make_shared<CommandItem>("skipcutscene"_J));
		toolsGroup->AddItem(std::make_shared<CommandItem>("skipconversation"_J));
		toolsGroup->AddItem(std::make_shared<CommandItem>("suicide"_J));
		toolsGroup->AddItem(std::make_shared<CommandItem>("heal"_J));
		toolsGroup->AddItem(std::make_shared<CommandItem>("cleardamage"_J));
		toolsGroup->AddItem(std::make_shared<CommandItem>("fillinventory"_J));
		toolsGroup->AddItem(std::make_shared<CommandItem>("openwardrobe"_J));

		auto clearWanted = std::make_shared<Group>("", 1);
		clearWanted->AddItem(std::make_shared<ConditionalItem>("neverwanted"_J, std::make_shared<CommandItem>("clearwanted"_J), true));
		clearWanted->AddItem(std::make_shared<BoolCommandItem>("neverwanted"_J));
		auto setWanted = std::make_shared<Group>("", 1);
		setWanted->AddItem(std::make_shared<IntCommandItem>("wantedslider"_J, "N\u00edvel"));
		setWanted->AddItem(std::make_shared<ConditionalItem>("freezewanted"_J, std::make_shared<CommandItem>("setwanted"_J), true));
		setWanted->AddItem(std::make_shared<BoolCommandItem>("freezewanted"_J));
		wantedGroup->AddItem(std::make_shared<ConditionalItem>("freezewanted"_J, clearWanted, true));
		wantedGroup->AddItem(std::make_shared<ConditionalItem>("neverwanted"_J, setWanted, true));

		movementGroup->AddItem(std::make_shared<BoolCommandItem>("standonvehicles"_J));
		movementGroup->AddItem(std::make_shared<BoolCommandItem>("disableactionmode"_J));
		movementGroup->AddItem(std::make_shared<BoolCommandItem>("superrun"_J));
		movementGroup->AddItem(std::make_shared<ConditionalItem>("superrun"_J, std::make_shared<FloatCommandItem>("moverateoverride"_J, std::nullopt, false)));
		movementGroup->AddItem(std::make_shared<ConditionalItem>("superrun"_J, std::make_shared<FloatCommandItem>("runsprintswimmultiplier"_J, std::nullopt, false)));
		movementGroup->AddItem(std::make_shared<BoolCommandItem>("superjump"_J));
		movementGroup->AddItem(std::make_shared<BoolCommandItem>("noclip"_J));
		movementGroup->AddItem(std::make_shared<ConditionalItem>("noclip"_J, std::make_shared<FloatCommandItem>("noclipspeed"_J)));
		movementGroup->AddItem(std::make_shared<BoolCommandItem>("freecam"_J));
		movementGroup->AddItem(std::make_shared<ConditionalItem>("freecam"_J, std::make_shared<FloatCommandItem>("freecamspeed"_J)));

		specialAbilityGroup->AddItem(std::make_shared<BoolCommandItem>("infspecialability"_J));
		auto specialInMp = std::make_shared<Group>("", 1);
		specialInMp->AddItem(std::make_shared<BoolCommandItem>("mpspecialability"_J, "Ativar no multijogador"));
		specialInMp->AddItem(std::make_shared<ConditionalItem>("mpspecialability"_J, std::make_shared<ListCommandItem>("selspecialability"_J, "##specialselect")));
		specialAbilityGroup->AddItem(std::move(specialInMp));

		main->AddItem(globalsGroup);
		main->AddItem(toolsGroup);
		main->AddItem(specialAbilityGroup);
		main->AddItem(wantedGroup);
		main->AddItem(movementGroup);
		auto attributes = std::make_shared<Group>("Atributos", 1);
		attributes->AddItem(std::make_shared<CommandItem>("lxskillsmax"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskillstamina"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskillstrength"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskilllung"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskilldriving"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskillflying"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskillshooting"_J));
		attributes->AddItem(std::make_shared<CommandItem>("lxskillstealth"_J));
		main->AddItem(attributes);
		AddCategory(std::move(main));
		AddCategory(BuildVisualsMenu());
		AddCategory(BuildAnimationsMenu());

		AddCategory(BuildWeaponsMenu());

		auto outfitEditorCategory = YimMenu::CreateOutfitsMenu();
		AddCategory(std::move(outfitEditorCategory));
		AddCategory(BuildWeaponWorkshopMenu());
		AddCategory(BuildSurvivalMenu());
	}
}
