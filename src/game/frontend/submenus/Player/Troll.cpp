#include "Troll.hpp"

namespace YimMenu::Submenus
{
	std::shared_ptr<Category> BuildTrollMenu()
	{
		auto menu = std::make_shared<Category>("Troll");

		auto general = std::make_shared<Group>("Geral");
		auto bounty = std::make_shared<Group>("Recompensa", 1);
		auto vehicle = std::make_shared<Group>("Ve\u00edculo");

		general->AddItem(std::make_shared<PlayerCommandItem>("sendsext"_J));
		general->AddItem(std::make_shared<PlayerCommandItem>("sendphantomcar"_J));
		general->AddItem(std::make_shared<PlayerCommandItem>("sendgooch"_J));
		general->AddItem(std::make_shared<PlayerCommandItem>("giveweapons"_J));

		bounty->AddItem(std::make_shared<IntCommandItem>("bountyamount"_J, "Valor"));
		bounty->AddItem(std::make_shared<BoolCommandItem>("anonymousbounty"_J, "An\u00f4nima"));
		bounty->AddItem(std::make_shared<PlayerCommandItem>("setbounty"_J));

		vehicle->AddItem(std::make_shared<PlayerCommandItem>("deleteveh"_J));

		menu->AddItem(general);
		menu->AddItem(bounty);
		menu->AddItem(vehicle);

		auto money = std::make_shared<Group>("Dinheiro (experimental)", 1);
		money->AddItem(std::make_shared<IntCommandItem>("lxmoneyraintotal"_J, std::nullopt, false));
		money->AddItem(std::make_shared<IntCommandItem>("lxmoneyraincount"_J));
		money->AddItem(std::make_shared<PlayerCommandItem>("lxmoneyrain"_J));
		menu->AddItem(money);

		return menu;
	}
}
