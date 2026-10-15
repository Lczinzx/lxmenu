#include <iostream>
#include <stdexcept>
#include <vector>
#include <nlohmann/json.hpp>
#include "../../src/core/frontend/QuickAccess.hpp"
#include "../../src/core/frontend/SearchText.hpp"
YimMenu::IStateSerializer* captured;
namespace YimMenu {
IStateSerializer::IStateSerializer(const std::string& name):m_SerComponentName(name),m_IsDirty(false){captured=this;}
}
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;
 auto& access=QuickAccess::Get();
 access.ToggleFavorite("rpmultiplierinput");access.ToggleFavorite("outfits");
 auto favorites=access.Favorites();
 check(favorites==std::vector<std::string>{"rpmultiplierinput","outfits"},"favorites use persistent identifiers");
 access.ToggleFavorite("outfits");check(access.Favorites().size()==1,"favorite toggle removes instead of duplicating");
 for(int i=0;i<30;++i)access.Record("cmd"+std::to_string(i));
 access.Record("cmd20");access.Record("cmd20");
 auto recent=access.Recent();
 check(recent.size()==20&&recent.front()=="cmd20"&&std::ranges::count(recent,"cmd20")==1,"recents bounded and newest first without duplicates");
 check(captured->IsStateDirty(),"recent activity signals persistence without opening central");
 nlohmann::json saved;captured->SaveState(saved);
 check(!captured->IsStateDirty(),"save acknowledges pending changes");
 access.ClearRecent();access.ToggleFavorite("rpmultiplierinput");captured->LoadState(saved);
 check(access.Favorites()==std::vector<std::string>{"rpmultiplierinput"}&&access.Recent()==recent,"favorites and recents survive serialization round trip");
 nlohmann::json malformed={{"favorites",nlohmann::json::array({"a","a",false,"",std::string(1025,'x'),"b"})},{"recent","bad"}};
 captured->LoadState(malformed);
 check(access.Favorites()==std::vector<std::string>{"a","b"}&&access.Recent().empty(),"malformed entries filtered without duplicate or oversized IDs");
 check(MatchesSearch("Proteção do Personagem", "PROTECAO personagem"),"Portuguese search ignores case and accents");
 check(MatchesSearch("Multiplicador de RP", "rp multi")&&!MatchesSearch("Veículos", "rp"),"search requires all terms and rejects unrelated options");
 check(MatchesSearch("qualquer função", "   "),"empty query lists available functions");
}
