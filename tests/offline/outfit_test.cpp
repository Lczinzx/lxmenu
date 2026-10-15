#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#define LOG(level) std::cerr
#include "../../src/game/backend/Outfit.cpp"

void require(bool result,const char* name){if(!result)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 YimMenu::outfitTestRoot=std::filesystem::path(argv[1]);
 using namespace YimMenu;using namespace YimMenu::Outfit;
 for(int i=0;i<12;++i)PED::components[i]={1,1,2};
 for(int i:{0,1,2,6,7})PED::props[i]={-1,-1};
 require(OutfitEditor::SaveOutfit("meu.traje.json",OutfitSaveFolder("","nova",true)),"save to new folder");
 auto saved=outfitTestRoot/"saved_outfits/nova/meu.traje.json";
 require(std::filesystem::exists(saved)&&!std::filesystem::exists(outfitTestRoot/"saved_outfits/meu.traje.json"),"correct destination and extension");
 PED::components[3]={0,0,0};
 require(OutfitEditor::ApplyOutfitFromJson("nova","meu.traje.json",false)&&PED::components[3]==std::array<int,3>{1,1,2},"save/load round trip with palette");
 require(OutfitEditor::SaveOutfit("ver\u00e3o","roupas \u00e7"),"UTF-8 names save");
 require(OutfitEditor::SaveOutfit("ver\u00e3o.JSON","roupas \u00e7")&&OutfitEditor::ApplyOutfitFromJson("roupas \u00e7","ver\u00e3o.json",false),"UTF-8 uppercase extension round trip");
 std::vector<std::string> folders,files;
 OutfitEditor::RefreshList("roupas \u00e7",folders,files);
 require(std::find(files.begin(),files.end(),"ver\u00e3o.json")!=files.end(),"UTF-8 names listed");
 auto write=[&](std::string name,const std::string& data){std::ofstream(outfitTestRoot/"saved_outfits/nova"/name)<<data;};
 int writes=PED::writes,clears=PED::clears;
 write("broken.json","{");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","broken.json",false)&&PED::writes==writes&&PED::clears==clears,"malformed JSON has no writes");
 write("invalid.json",R"({"model":1234,"components":{"999":{"drawable_id":1,"texture_id":0}},"props":{}})");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","invalid.json",false)&&PED::writes==writes,"invalid component ID rejected");
 write("limits.json",R"({"model":1234,"components":{"3":{"drawable_id":100,"texture_id":0}},"props":{}})");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","limits.json",false)&&PED::writes==writes,"invalid variation rejected atomically");
 write("texture.json",R"({"model":1234,"components":{"3":{"drawable_id":1,"texture_id":100}},"props":{}})");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","texture.json",false)&&PED::writes==writes,"invalid texture rejected");
 write("model.json",R"({"model":9999,"components":{"3":{"drawable_id":1,"texture_id":0}},"props":{}})");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","model.json",false)&&PED::writes==writes,"different model rejected");
 PED::props[1]={2,1};auto glasses=PED::props[1];
 write("partial.json",R"({"model":1234,"components":{"3":{"drawable_id":2,"texture_id":1}},"props":{"0":{"drawable_id":-1,"texture_id":-1}}})");
 require(OutfitEditor::ApplyOutfitFromJson("nova","partial.json",false)&&PED::props[0][0]==-1&&PED::props[1]==glasses,"clear prop and preserve unspecified slots");
 write("hair.json",R"({"model":1234,"components":{"2":{"drawable_id":3,"texture_id":2}},"props":{}})");
 auto hair=PED::components[2];
 require(OutfitEditor::ApplyOutfitFromJson("nova","hair.json",false)&&PED::components[2]==hair,"hair excluded when unchecked");
 require(OutfitEditor::ApplyOutfitFromJson("nova","hair.json",true)&&PED::components[2][0]==3,"hair applied when checked");
 write("type.json",R"({"model":1234,"components":{"3":{"drawable_id":"bad","texture_id":0}}})");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","type.json",false),"wrong field types rejected");
 write("badkey.json",R"({"model":1234,"components":{"3oops":{"drawable_id":1,"texture_id":0}}})");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","badkey.json",false),"non-integer key rejected");
 require(!OutfitEditor::SaveOutfit("../escape","nova")&&!OutfitEditor::SaveOutfit("CON","nova")&&!OutfitEditor::SaveOutfit("name","../escape"),"invalid names and paths rejected");
 require(!OutfitEditor::ApplyOutfitFromJson("nova","",false),"empty selection rejected");
 std::filesystem::create_directory(outfitTestRoot/"saved_outfits/nova/directory.json");
 OutfitEditor::RefreshList("nova",folders,files);
 require(std::find(files.begin(),files.end(),"directory.json")==files.end()&&std::is_sorted(files.begin(),files.end()),"list contains sorted regular files");
 ComponentData item;item.drawable_id=99;item.drawable_id_max=-1;OutfitEditor::CheckBoundsDrawable(item,-1);
 require(item.drawable_id==-1,"no prop variations keeps clear sentinel");
 item.texture_id=-10;item.texture_id_max=2;OutfitEditor::CheckBoundsTexture(item,0);require(item.texture_id==0,"texture never negative");
 OutfitComponents changes;changes.items.clear();changes.items[3]={"",2,1,1};
 OutfitProps changedProps;changedProps.items.clear();changedProps.items[0]={"",2,1};
 const auto beforeComponents=PED::components;
 const auto beforeProps=PED::props;
 require(OutfitEditor::SetSelfOutfit(changes,changedProps,true)&&OutfitEditor::HasUndoFor(1,1234),"outfit edit creates undo point");
 require(OutfitEditor::UndoLastChange()&&PED::components==beforeComponents&&PED::props==beforeProps,"undo restores all components palettes and cleared props");
 changes.items[3].drawable_id=4;OutfitEditor::SetSelfOutfit(changes,changedProps,true);
 OutfitTest::model=9999;writes=PED::writes;
 require(!OutfitEditor::UndoLastChange()&&PED::writes==writes&&!OutfitEditor::HasUndoFor(1,1234),"character model change discards undo without writes");
 OutfitTest::model=1234;
 for(int i=0;i<25;++i){changes.items[3].drawable_id=i%5;OutfitEditor::SetSelfOutfit(changes,changedProps,true);}
 int undone=0;while(OutfitEditor::UndoLastChange())++undone;
 require(undone==20,"outfit undo history bounded to twenty changes");
 OutfitEditor::CaptureUndoPoint();PED::components[3]={0,0,0};
 require(OutfitEditor::UndoLastChange()&&PED::components[3]!=std::array<int,3>{0,0,0},"explicit snapshot supports random outfit undo");
 OutfitEditor::CaptureUndoPoint();OutfitTest::handle=2;writes=PED::writes;
 require(!OutfitEditor::UndoLastChange()&&PED::writes==writes,"respawned ped cannot receive old undo snapshot");
 OutfitTest::handle=0;
 require(!OutfitEditor::SaveOutfit("absent","nova")&&!OutfitEditor::ApplyOutfitFromJson("nova","partial.json",false),"missing ped fails without native writes");
}
