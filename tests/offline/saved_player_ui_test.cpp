#include <utility>
#include <iostream>
#include <stdexcept>
#include "SavedPlayerUiTest.hpp"
#ifndef SAVED_PLAYER_UI_SOURCE
#define SAVED_PLAYER_UI_SOURCE "../../src/game/frontend/submenus/Network/SavedPlayers.cpp"
#endif
#include SAVED_PLAYER_UI_SOURCE
void Check(bool ok,const char* text){if(!ok)throw std::runtime_error(text);std::cout<<"PASS "<<text<<'\n';}
int main()
{
    using namespace YimMenu;using namespace SavedUiTest;using namespace Submenus;
    constexpr std::uint64_t original=0x12345678abcULL,replacement=0x987654321abULL;
    players[original]={};g_SelectedRid=original;g_SelectedPlayer=players[original];
    click="Entrar";RenderPlayerEditor();g_SelectedRid=replacement;Drain();
    Check(joins.size()==1&&joins[0]==original,"saved-player join uses the captured 64-bit RID when selection changes before the job");
    g_SelectedRid=original;g_SelectedPlayer=players[original];scalar=replacement;RenderPlayerEditor();
    Check(oldId==original&&newId==replacement,"editing a Rockstar ID passes the full previous 64-bit value to the database");
    click="Adicionar";input="first-user";RenderAddNewPlayer();
    input="second-user";RenderAddNewPlayer();Drain();
    Check(resolvedName=="first-user"&&addedName=="first-user"&&addedId==987654321,"queued add-player keeps both queried and stored usernames from the original click");
    click="Adicionar";input="stable-user";RenderAddNewPlayer();
    onResolve=[] {input="changed-during-lookup";RenderAddNewPlayer();};Drain();
    Check(resolvedName=="stable-user"&&addedName=="stable-user","username changes while lookup yields cannot rename a different resolved player");
    SavedPlayerStore::Record longName;longName.m_Name=std::string(80,'x');select=true;RenderPlayerItem(original,&longName);
    Check(g_SelectedPlayerName[sizeof(g_SelectedPlayerName)-1]=='\0'&&std::strlen(g_SelectedPlayerName)==23,"saved-player editor always terminates its fixed-size name buffer");
    g_SelectedRid=replacement;g_SelectedPlayer=players.at(replacement);scalar=0;RenderPlayerEditor();
    Check(g_SelectedRid==replacement&&g_SelectedPlayer,"invalid replacement ID preserves the editor selection");
    players[original]={};scalar=original;RenderPlayerEditor();
    Check(g_SelectedRid==replacement&&players.contains(original)&&players.contains(replacement),"duplicate Rockstar ID cannot merge or erase either saved player");
    click="Entrar";RenderPlayerEditor();players.erase(replacement);Drain();
    Check(joins.size()==1,"join queued for a removed saved player is discarded");
    RenderPlayerEditor();Check(!g_SelectedPlayer&&g_SelectedRid==0,"editor drops an externally removed selection without dereferencing it");
    g_SelectedRid=original;g_SelectedPlayer=players.at(original);++players.at(original).generation;
    RenderPlayerEditor();Check(!g_SelectedPlayer,"recreated record with the same RID invalidates the old editor selection");
    Check(ShouldRenderPlayer("João Silva","SILVA joao"),"saved-player search matches accented names and words beyond the prefix");
}
