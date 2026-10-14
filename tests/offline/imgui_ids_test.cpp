#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <optional>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <imgui.h>
namespace YimMenu::Localization {const char* Text(const char* text){return text;}}
#include "../../src/core/frontend/manager/Category.cpp"
struct Button:YimMenu::UIItem {ImGuiID id=0;int draws=0;void Draw()override{ImGui::Button("Definir");id=ImGui::GetItemID();++draws;}};
int main(){
 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={800,600};io.DeltaTime=1.f/60;
 unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
 auto a=std::make_shared<Button>(),b=std::make_shared<Button>();
 YimMenu::Category category("Test");category.AddItem(std::shared_ptr<YimMenu::UIItem>(a));category.AddItem(std::shared_ptr<YimMenu::UIItem>(b));
 ImGuiID previous=0;
 for(int frame=0;frame<2;++frame){ImGui::NewFrame();ImGui::Begin("Test");category.Draw();ImGui::End();ImGui::Render();
  if(a->id==b->id||!a->id)throw std::runtime_error("colliding button IDs");
  if(frame&&a->id!=previous)throw std::runtime_error("unstable button ID");previous=a->id;
 }
 if(a->draws!=2||b->draws!=2)throw std::runtime_error("missing button rendering");
 std::cout<<"PASS actual ImGui category renders every item with distinct stable IDs\n";
 ImGui::DestroyContext();
}
