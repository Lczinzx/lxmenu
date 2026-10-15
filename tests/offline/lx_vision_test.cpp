#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/commands/Commands.hpp"

namespace YimMenu
{
    Command::Command(std::string name, std::string label, std::string description, int)
        : m_Name(name), m_Label(label), m_Description(description), m_Hash(Joaat(name)) { Commands::AddCommand(this); }
    void Command::Call() { OnCall(); }
    void Command::MarkDirty() {}
    IStateSerializer::IStateSerializer(const std::string& name) : m_SerComponentName(name), m_IsDirty(false) {}
    Commands::Commands() : IStateSerializer("test") {}
    void Commands::SaveStateImpl(nlohmann::json&) {}
    void Commands::LoadStateImpl(nlohmann::json&) {}
    void Commands::AddCommandImpl(Command* command) { m_Commands[command->GetHash()] = command; }
    Command* Commands::GetCommandImpl(joaat_t hash)
    {
        const auto found = m_Commands.find(hash);
        return found == m_Commands.end() ? nullptr : found->second;
    }
    void Commands::AddBoolCommandImpl(BoolCommand* command) { m_BoolCommands.push_back(command); }
    void Commands::AddLoopedCommandImpl(LoopedCommand* command) { m_LoopedCommands.push_back(command); }
}
#include "../../src/core/commands/BoolCommand.cpp"
#include "../../src/core/commands/LoopedCommand.cpp"
#include "../../src/game/features/self/LXVision.cpp"

void Check(bool ok, const char* name)
{
    if (!ok) throw std::runtime_error(name);
    std::cout << "PASS " << name << '\n';
}
void Drain()
{
    int remaining = 32;
    while (!YimMenu::FiberPool::jobs.empty())
    {
        if (!remaining--) throw std::runtime_error("As transições de visão não terminaram");
        YimMenu::FiberPool::RunNext();
    }
}
int main()
{
    using namespace YimMenu;
    using namespace YimMenu::Features;
    using namespace YimMenu::VisionTest;
    Check(Commands::GetCommand("lxnightvision"_J) == &_LXNightVision
        && Commands::GetCommand("lxthermalvision"_J) == &_LXThermalVision
        && Commands::GetCommand("lxhidehud"_J) == &_LXHideHud
        && Commands::GetCommand("lxhideradar"_J) == &_LXHideRadar,
        "Os quatro comandos reais usam os IDs esperados");
    Check(writes.empty(), "O registro dos comandos não altera o jogo");

    _LXNightVision.SetState(true);
    Check(writes.empty() && !_LXNightVision.IsReady(), "As nativas aguardam o callback na fibra");
    Drain();
    Check(night && !thermal && _LXNightVision.IsReady(), "O callback aciona a nativa de visão noturna");
    night = false;
    _LXNightVision.Tick();
    Check(night && !thermal, "O tick mantém apenas a visão selecionada");
    _LXThermalVision.SetState(true);
    Drain();
    Check(thermal && !night && !_LXNightVision.GetState() && _LXThermalVision.GetState(), "Trocar para térmica desativa a noturna sem restauração atrasada");
    Check(nightReads == 1 && thermalReads == 1, "A troca de visão preserva a captura original compartilhada");
    _LXThermalVision.SetState(false);
    Drain();
    Check(!night && !thermal, "Desativar a última visão restaura os dois efeitos originais");

    thermal = true;
    _LXNightVision.SetState(true); Drain();
    _LXThermalVision.SetState(true); Drain();
    _LXThermalVision.SetState(false); Drain();
    Check(thermal && !night, "A visão térmica anterior ao menu é restaurada após trocas");
    thermal = false; night = true;
    _LXThermalVision.SetState(true); Drain();
    _LXNightVision.SetState(true); Drain();
    _LXNightVision.SetState(false); Drain();
    Check(night && !thermal, "A visão noturna anterior ao menu também é preservada");
    night = false;
    writes.clear();
    _LXNightVision.SetState(true); _LXNightVision.SetState(false); Drain();
    Check(writes.empty() && !night && !thermal, "Ativar e cancelar antes da fibra não altera nem restaura uma captura inexistente");
    _LXNightVision.SetState(true); _LXThermalVision.SetState(true); Drain();
    Check(!night && thermal && !_LXNightVision.GetState(), "Ativações rápidas respeitam a última opção com fila LIFO");
    _LXThermalVision.SetState(false); Drain();
    Check(!mixedVision, "Nenhuma troca ativa as duas visões simultaneamente");

    _LXHideHud.SetState(true); Drain();
    Check(!hudVisible && radarVisible, "Ocultar HUD não escreve no controle do radar");
    hudVisible = true; _LXHideHud.Tick();
    Check(!hudVisible, "O tick reaplica a ocultação do HUD");
    _LXHideHud.SetState(false); Drain();
    Check(hudVisible && radarVisible, "Desativar HUD restaura sua visibilidade original");
    hudVisible = false;
    _LXHideHud.SetState(true); Drain(); _LXHideHud.SetState(false); Drain();
    Check(!hudVisible, "HUD originalmente oculto não é exibido ao desativar");

    _LXHideRadar.SetState(true); Drain();
    Check(!radarVisible && !hudVisible, "Ocultar radar preserva o HUD previamente oculto");
    radarVisible = true; _LXHideRadar.Tick();
    Check(!radarVisible, "O tick mantém o radar oculto");
    _LXHideRadar.SetState(false); Drain();
    Check(radarVisible && !hudVisible, "Desativar radar restaura apenas sua visibilidade original");
    radarVisible = false;
    _LXHideRadar.SetState(true); Drain(); _LXHideRadar.SetState(false); Drain();
    Check(!radarVisible, "Radar originalmente oculto não é exibido ao desativar");

    hudVisible = radarVisible = true; thermal = true;
    _LXHideHud.SetState(true); _LXHideRadar.SetState(true); _LXNightVision.SetState(true); Drain();
    _LXHideHud.Shutdown(); _LXHideRadar.Shutdown(); _LXNightVision.Shutdown(); _LXThermalVision.Shutdown();
    Drain();
    Check(hudVisible && radarVisible && thermal && !night, "O desligamento dos comandos restaura os estados anteriores de todos os efeitos");
}
