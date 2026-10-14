#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <functional>
#include <string>
#include <string_view>
#include <memory>
#include <optional>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <imgui.h>
#include "../../src/game/frontend/items/Button.cpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;
 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={800,600};io.DeltaTime=1.f/60;
 unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
 int clicks=0;std::string source="Definir SUFIXO";
 auto button=std::make_unique<Button>(std::string_view(source.data(),7),[&]{++clicks;});source="Alterado";
 ImVec2 center{};bool idsMatch=true;
 auto frame=[&]{
  ImGui::NewFrame();ImGui::SetNextWindowPos({20,20});ImGui::SetNextWindowSize({400,300});ImGui::Begin("fixture");
  const auto expected=ImGui::GetID("Definir");button->Draw();idsMatch&=ImGui::GetItemID()==expected;
  auto minimum=ImGui::GetItemRectMin(),maximum=ImGui::GetItemRectMax();center={(minimum.x+maximum.x)*.5f,(minimum.y+maximum.y)*.5f};
  ImGui::End();ImGui::Render();
 };
 frame();frame();check(idsMatch,"actual button owns bounded label despite source change and suffix");
 io.AddMousePosEvent(center.x,center.y);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();
 check(FiberPool::jobs.size()==1&&clicks==0,"actual ImGui click queues callback once");
 button.reset();FiberPool::RunNext();check(clicks==1,"button callback remains valid after item destruction before execution");
 ImGui::DestroyContext();
}
