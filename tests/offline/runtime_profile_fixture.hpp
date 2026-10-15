#pragma once
#include <iostream>
#include <stdexcept>
#include <ranges>
#include <vector>
#include <unordered_map>
#include <optional>
#include <imgui.h>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/commands/Commands.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){}
void Command::MarkDirty(){}
IStateSerializer::IStateSerializer(const std::string& n):m_SerComponentName(n),m_IsDirty(false){}
Commands::Commands():IStateSerializer("test"){}
void Commands::SaveStateImpl(nlohmann::json&){}
void Commands::LoadStateImpl(nlohmann::json&){}
void Commands::AddBoolCommandImpl(BoolCommand*){}
namespace Localization {const char* Text(const char* text){return text;}}
}
#include "../../src/core/commands/BoolCommand.cpp"
#include "../../src/core/commands/IntCommand.cpp"
#include "../../src/core/commands/FloatCommand.cpp"
#include "../../src/core/commands/ListCommand.cpp"
#include "../../src/core/commands/ColorCommand.cpp"
#include "../../src/core/commands/Vector3Command.cpp"
#include "../../src/core/commands/StringCommand.cpp"
#include "../../src/core/commands/RuntimeProfile.hpp"
struct Toggle:YimMenu::BoolCommand{using BoolCommand::BoolCommand;int on=0,off=0;void OnEnable()override{++on;}void OnDisable()override{++off;}};
struct Integer:YimMenu::IntCommand{using IntCommand::IntCommand;int changes=0;void OnChange()override{++changes;}};
struct Action:YimMenu::Command{using Command::Command;int calls=0;void OnCall()override{++calls;}};
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
