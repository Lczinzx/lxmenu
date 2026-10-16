#define NOMINMAX
#define IMGUI_DEFINE_MATH_OPERATORS
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <imgui.h>
#include <imgui_internal.h>
#include <nlohmann/json.hpp>
#include "core/frontend/CompactUI.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/fonts/Fonts.hpp"
namespace YimMenu
{
    namespace Localization { const char* Text(const char* text) { return text; } }
    void UIManager::AddSubmenuImpl(const std::shared_ptr<Submenu>&& s) { m_Submenus.push_back(s); if (!m_ActiveSubmenu) m_ActiveSubmenu=s; }
    void UIManager::SetActiveSubmenuImpl(const std::shared_ptr<Submenu> s) { m_ActiveSubmenu=s; }
    std::shared_ptr<Submenu> UIManager::GetActiveSubmenuImpl() { return m_ActiveSubmenu; }
    void SyncColorCommandsToStyle() {}
    void DrawQuickSearch() { static char query[128]{}; ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##compactSearch","Buscar no lxmenu...",query,sizeof(query)); }
}
#include "../../src/core/frontend/manager/Category.cpp"
#include "../../src/core/frontend/manager/Submenu.cpp"
#include "../../src/core/frontend/manager/styles/LXMenu/LXMenu.cpp"
using namespace YimMenu;
void Check(bool v,const char* text) { if(!v) throw std::runtime_error(text); std::cout<<"PASS "<<text<<'\n'; }
struct Fields : UIItem
{
    ImRect checkbox,number; bool enabled=false,showNumber=true; int value=120;
    void Draw() override
    {
        ImGui::TextUnformatted("Interface");
        { CompactUI::Row row("Estilo da interface"); if(ImGui::BeginCombo(row.Label(),"lxmenu compacto"))ImGui::EndCombo(); }
        ImGui::TextUnformatted("Sobreposição");
        { CompactUI::Row row("Ativar sobreposição",18); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(2,2)); ImGui::Checkbox(row.Label(),&enabled); checkbox=ImRect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax()); ImGui::PopStyleVar(); }
        if(showNumber) { CompactUI::Row row("Nível desejado (1 a 8000)"); ImGui::InputInt(row.Label(),&value); number=ImRect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax()); }
        ImGui::TextUnformatted("Conversa");
        ImGui::Button("Limpar conversa");
    }
};
void Frame() { ImGui::NewFrame(); RenderLXCompactTheme(); ImGui::Render(); }
void Export(const std::filesystem::path& folder)
{
    std::filesystem::create_directories(folder); auto* draw=ImGui::GetDrawData(); nlohmann::json result;
    result["display"]={draw->DisplaySize.x,draw->DisplaySize.y}; result["lists"]=nlohmann::json::array();
    for(auto* list:draw->CmdLists) { nlohmann::json record;record["v"]=nlohmann::json::array();record["i"]=nlohmann::json::array();record["c"]=nlohmann::json::array();
        for(auto& v:list->VtxBuffer)record["v"].push_back({v.pos.x,v.pos.y,v.uv.x,v.uv.y,v.col});
        for(auto i:list->IdxBuffer)record["i"].push_back(i);
        for(auto& c:list->CmdBuffer)if(!c.UserCallback&&c.ElemCount)record["c"].push_back({c.ClipRect.x,c.ClipRect.y,c.ClipRect.z,c.ClipRect.w,c.ElemCount,c.IdxOffset,c.VtxOffset,c.GetTexID()});
        result["lists"].push_back(record);
    }
    result["textures"]=nlohmann::json::array();
    for(auto* t:ImGui::GetIO().Fonts->TexList) {const auto id=t->GetTexID(); const auto name="atlas-"+std::to_string(id)+".rgba";result["textures"].push_back({id,t->Width,t->Height,t->BytesPerPixel,name});std::ofstream f(folder/name,std::ios::binary);f.write(reinterpret_cast<const char*>(t->GetPixels()),t->Width*t->Height*t->BytesPerPixel);}
    std::ofstream(folder/"draw.json")<<result.dump();
}
int Run(int argc,char** argv)
{
    ImGui::CreateContext(); auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1280,800};io.DeltaTime=1.f/60;io.BackendFlags|=ImGuiBackendFlags_RendererHasTextures;
    ImFontConfig config;config.FontDataOwnedByAtlas=false;
    Menu::Font::g_DefaultFont=io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(Fonts::MainFont),sizeof(Fonts::MainFont),14,&config);
    Menu::Font::g_ChildTitleFont=Menu::Font::g_DefaultFont;
    Menu::Font::g_AwesomeFont=io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(Fonts::IconFont),sizeof(Fonts::IconFont),16,&config);
    ImGui::GetStyle().Colors[ImGuiCol_CheckMark]={.88f,.12f,.20f,1};
    auto fields=std::make_shared<Fields>();
    const char* names[]={"Personagem","Veículo","Teletransporte","Rede","Jogadores","Mundo","Progresso","Configurações","Depuração","Central"};
    const char* icons[]={"\xef\x80\x87","\xef\x86\xb9","\xef\x8f\x85","\xef\x83\xa8","\xef\x83\x80","\xef\x82\xac","\xef\x93\x80","\xef\x80\x93","\xef\x84\xa0","\xef\x80\x85"};
    std::shared_ptr<Submenu> settings;
    for(int i=0;i<10;++i) {auto s=std::make_shared<Submenu>(names[i],icons[i]);std::shared_ptr<Category> selected;
        for(auto* label:{"Atalhos","Interface","Jogo","Personalizar","Scripts Lua"}) {auto c=std::make_shared<Category>(label);c->AddItem(std::shared_ptr<UIItem>(fields));if(c->m_Name=="Interface")selected=c;s->AddCategory(std::move(c));}
        s->SetActiveCategory(selected);if(s->m_Name=="Configurações")settings=s;UIManager::AddSubmenu(std::move(s));}
    UIManager::SetActiveSubmenu(settings);
    auto old=ImGui::GetStyle();
    for(int i=0;i<3;++i) {Frame();for(auto* t:io.Fonts->TexList){if(t->Status!=ImTextureStatus_WantDestroy){t->SetTexID((ImTextureID)t->UniqueID);t->SetStatus(ImTextureStatus_OK);}}}
    auto* window=ImGui::FindWindowByName("lxmenu###LXCompactV2");
    Check(window&&(window->Flags&ImGuiWindowFlags_NoTitleBar),"native compact has no extra title bar");
    Check(window->Pos.x>=0&&window->Pos.y>=0&&window->Pos.x+window->Size.x<=1280&&window->Pos.y+window->Size.y<=800,"native window starts centered within the viewport");
    Check(std::abs(window->Size.x-960)<1&&std::abs(window->Size.y-650)<1,"native default dimensions match compact specification");
    Check(fields->checkbox.Min.x>fields->number.Min.x&&fields->checkbox.Min.y<fields->number.Min.y,"native checkbox is aligned right and separate from numeric row");
    Check(std::abs(fields->number.GetWidth()-142)<6,"native numeric field uses preview column width");
    Check(!CompactUI::Active()&&ImGui::GetStyle().FramePadding.x==old.FramePadding.x&&ImGui::GetStyle().Colors[ImGuiCol_WindowBg].x==old.Colors[ImGuiCol_WindowBg].x,"compact appearance and row scope restore other themes");
    auto p=fields->checkbox.GetCenter();io.AddMousePosEvent(p.x,p.y);io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();
    Check(fields->enabled,"real native compact checkbox responds to mouse click");
    io.DisplaySize={640,480};Frame();
    Check(window->Pos.x>=0&&window->Pos.y>=0&&window->Pos.x+window->Size.x<=640&&window->Pos.y+window->Size.y<=480,"native compact remains on screen after resolution change");
    Check(fields->number.Min.x>=window->Pos.x&&fields->number.Max.x<window->Pos.x+window->Size.x,"native numeric row fits a narrow viewport");
    io.DisplaySize={1280,800};fields->showNumber=false;fields->enabled=false;Frame();Frame();
    if(argc>1)Export(argv[1]);
    for(auto* t:io.Fonts->TexList){t->SetTexID(ImTextureID_Invalid);t->SetStatus(ImTextureStatus_Destroyed);}
    ImGui::DestroyContext();
    return 0;
}
int main(int argc,char** argv){std::cout<<std::unitbuf;try{return Run(argc,argv);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
