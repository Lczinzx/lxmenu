#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>
#include <memory>
#include <vector>
#include <optional>
#include <functional>
#include <ranges>
#include <unordered_map>
#include <imgui.h>
#include "../../src/core/frontend/NavigationIndex.hpp"
namespace YimMenu {
namespace Localization {const char* Text(const char* text){return text;}}
IStateSerializer::IStateSerializer(const std::string& n):m_SerComponentName(n),m_IsDirty(false){}
Commands::Commands():IStateSerializer("test"){}
void Commands::SaveStateImpl(nlohmann::json&){}
void Commands::LoadStateImpl(nlohmann::json&){}
void Commands::AddCommandImpl(Command* c){m_Commands[c->GetHash()]=c;}
Command* Commands::GetCommandImpl(joaat_t hash){auto it=m_Commands.find(hash);return it==m_Commands.end()?nullptr:it->second;}
void Commands::RemoveCommandImpl(Command* c){m_Commands.erase(c->GetHash());}
Command::Command(std::string n,std::string l,std::string d,int):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){Commands::AddCommand(this);}
void Command::MarkDirty(){}
void UIManager::AddSubmenuImpl(const std::shared_ptr<Submenu>&& sub){m_Submenus.push_back(sub);}
}
#include "../../src/core/frontend/manager/Category.cpp"
#include "../../src/core/frontend/manager/Submenu.cpp"
struct Action:YimMenu::Command{using Command::Command;int calls=0;void OnCall()override{++calls;}};
struct Item:YimMenu::UIItem{
 int draws=0,checks=0;std::vector<std::shared_ptr<UIItem>> children;
 Item(std::string label,std::optional<std::uint32_t> hash={}){m_SearchLabel=label;m_SearchCommand=hash;}
 void Draw()override{++draws;}bool CanDraw()override{++checks;return false;}
 std::vector<std::shared_ptr<UIItem>> SearchChildren()const override{return children;}
};
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;
 Action action("rpinput","Multiplicador de RP","Descrição pesquisável");
 auto menu=std::make_shared<Submenu>("Personagem");
 auto category=std::make_shared<Category>("Atributos");
 auto group=std::make_shared<Item>("Valores");
 auto nested=std::make_shared<Item>("");auto leaf=std::make_shared<Item>("",action.GetHash());
 nested->children.push_back(leaf);group->children.push_back(nested);category->AddItem(group);
 menu->AddCategory(std::shared_ptr<Category>(category));UIManager::AddSubmenu(std::shared_ptr<Submenu>(menu));
 auto central=std::make_shared<Submenu>("Central");central->AddCategory(std::make_shared<Category>("Busca global"));UIManager::AddSubmenu(std::shared_ptr<Submenu>(central));
 const auto index=BuildNavigationIndex();
 auto result=std::ranges::find(index,"rpinput",&NavigationEntry::id);
 check(result!=index.end()&&result->label=="Multiplicador de RP"&&result->description=="Descrição pesquisável","search indexes real registered label and description");
 check(result->submenu==menu&&result->category==category&&result->path=="Personagem / Atributos / Valores","nested result retains exact original destination");
 check(!action.calls&&!group->draws&&!leaf->draws&&!leaf->checks,"indexing never executes buttons or evaluates contextual GTA conditions");
 check(std::ranges::none_of(index,[](const auto& e){return e.submenu->m_Name=="Central";}),"central is excluded to prevent recursive index");
 nested->children.push_back(leaf);
 check(std::ranges::count(BuildNavigationIndex(),"rpinput",&NavigationEntry::id)==1,"duplicated command controls produce a single result");
 Commands::RemoveCommand(&action);
 const auto removed=BuildNavigationIndex();
 check(std::ranges::find(removed,"rpinput",&NavigationEntry::id)==removed.end(),"removed runtime commands not retained in index");
}
