#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <iostream>
#include "../../src/core/settings/JsonArchive.hpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(int argc,char** argv){
 if(argc!=2)return 2;
 using namespace YimMenu::JsonArchive;
 const auto path=std::filesystem::path(argv[1])/"archive.json";
 auto backup=path;backup+=L".bak";
 WriteWithBackup(path,{{"value",1}});
 check(Read(path)["value"]==1&&!std::filesystem::exists(backup),"first atomic save does not invent backup");
 WriteWithBackup(path,{{"value",2}});
 check(Read(path)["value"]==2&&Read(backup)["value"]==1,"automatic backup preserves previous valid configuration");
 WriteWithBackup(path,{{"value",2}});
 check(Read(backup)["value"]==1,"unchanged writes do not rotate useful backup");
 {std::ofstream corrupt(path);corrupt<<"{";}
 WriteWithBackup(path,{{"value",3}});
 check(Read(path)["value"]==3&&Read(backup)["value"]==1,"corrupt source never overwrites good backup");
 {std::ofstream wrong(path);wrong<<"[]";}
 WriteWithBackup(path,{{"value",4}});
 check(Read(path)["value"]==4&&Read(backup)["value"]==1,"wrong root type cannot overwrite good backup");
 auto marker=path;marker+=L".restore";
 Write(marker,Read(backup));Write(path,Read(marker));
 check(Read(path)["value"]==1,"restore marker round trip keeps original values");
 auto handle=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
 check(handle!=INVALID_HANDLE_VALUE,"fixture locks existing configuration");
 bool failed=false;try{Write(path,{{"value",99}});}catch(const std::exception&){failed=true;}
 CloseHandle(handle);
 check(failed&&Read(path)["value"]==1,"failed atomic replacement preserves original file");
 check(ProfileKey("../escape").find_first_not_of("0123456789abcdef")==std::string::npos&&ProfileKey("A")!=ProfileKey("a"),"profile names cannot escape folder or collide by Windows case");
 bool empty=false;try{ProfileKey("  ");}catch(const std::invalid_argument&){empty=true;}
 check(empty&&!ProfileKey("Missões ç").empty(),"profile names support Portuguese and reject blank input");
}
