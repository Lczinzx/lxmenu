#include "QuickTools.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/frontend/QuickAccess.hpp"
#include "core/frontend/SearchText.hpp"
#include "core/frontend/NavigationIndex.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/RuntimeProfile.hpp"
#include "core/settings/Settings.hpp"
#include "core/settings/JsonArchive.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/OrderedCallbacks.hpp"
#include "game/frontend/items/Items.hpp"
#include "misc/cpp/imgui_stdlib.h"
#include <set>

namespace YimMenu
{
    namespace
    {
        void DrawEntries(int mode)
        {
            static std::string query;
            auto& access = QuickAccess::Get();
            auto entries = BuildNavigationIndex();
            auto favorites = access.Favorites();
            const auto recent = access.Recent();
            if (mode == 0)
            {
                ImGui::SetNextItemWidth(-1);
                ImGui::InputTextWithHint("##globalSearch", "Buscar função, comando ou área...", &query);
            }
            if (mode == 2)
            {
                if (ImGui::Button("Limpar recentes")) access.ClearRecent();
                std::ranges::stable_sort(entries, [&](const auto& a, const auto& b) {
                    return std::ranges::find(recent, a.id) < std::ranges::find(recent, b.id);
                });
            }
            ImGui::TextWrapped("Abrir leva à área original da função. Opções condicionais dependem do contexto atual.");
            ImGui::Separator();
            int count = 0;
            for (const auto& entry : entries)
            {
                const bool favorite = std::ranges::find(favorites, entry.id) != favorites.end();
                if (mode == 1 && !favorite) continue;
                if (mode == 2 && std::ranges::find(recent, entry.id) == recent.end()) continue;
                if (mode == 0 && !MatchesSearch(entry.label + " " + entry.id + " " + entry.path + " " + entry.description, query)) continue;
                ++count;
                ImGui::PushID(entry.id.c_str());
                if (ImGui::SmallButton(favorite ? "Remover favorito" : "+ Favorito")) access.ToggleFavorite(entry.id);
                ImGui::SameLine();
                if (ImGui::Button(("Abrir: " + entry.label).c_str()))
                {
                    access.Record(entry.id);
                    entry.submenu->SetActiveCategory(entry.category);
                    UIManager::SetActiveSubmenu(entry.submenu);
                    UIManager::SetShowContentWindow(true);
                }
                ImGui::TextDisabled("%s", entry.path.c_str());
                if (!entry.description.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", entry.description.c_str());
                ImGui::Separator();
                ImGui::PopID();
            }
            if (!count) ImGui::TextWrapped("Nenhum resultado disponível nesta lista.");
        }

        struct ProfileUI
        {
            std::string name, selected;
            std::mutex mutex;
            std::string message;
            std::atomic<bool> busy{false};
            OrderedCallbacks actions;
            void Run(std::function<std::string()> action)
            {
                if (busy.exchange(true)) return;
                if (actions.Push([this, action = std::move(action)] {
                    std::string result;
                    try { result = action(); } catch (const std::exception& e) { result = e.what(); }
                    { std::lock_guard lock(mutex); message = result; }
                    busy = false;
                })) FiberPool::Push([this] { actions.Drain(); });
            }
        };
        std::filesystem::path ProfileFolder()
        {
            auto folder = std::filesystem::path(Settings::GetFilePath()).parent_path() / "profiles";
            std::filesystem::create_directories(folder);
            return folder;
        }
        void DrawProfiles()
        {
            static ProfileUI ui;
            ImGui::TextWrapped("Perfis guardam os valores e opções dos comandos. Carregá-los aplica as preferências pelos controles existentes.");
            ImGui::BeginDisabled(ui.busy);
            ImGui::InputTextWithHint("Nome##profile", "Nome do perfil", &ui.name);
            if (ImGui::Button("Salvar perfil atual"))
                ui.Run([name = ui.name] {
                    const auto key = JsonArchive::ProfileKey(name);
                    nlohmann::json commands = nlohmann::json::object();
                    for (auto& [hash, command] : Commands::GetCommands())
                        if (RuntimeProfile::Supports(command)) command->SaveState(commands[command->GetName()]);
                    JsonArchive::WriteWithBackup(ProfileFolder() / (key + ".json"), {{"version", 1}, {"name", name}, {"commands", commands}});
                    return "Perfil salvo: " + name;
                });
            static std::vector<std::pair<std::string, std::string>> profiles;
            static std::string listError;
            static std::chrono::steady_clock::time_point nextRefresh{};
            if (std::chrono::steady_clock::now() >= nextRefresh)
            {
                nextRefresh = std::chrono::steady_clock::now() + std::chrono::seconds(1);
                try
                {
                    std::vector<std::pair<std::string, std::string>> updated;
                    for (const auto& file : std::filesystem::directory_iterator(ProfileFolder()))
                    {
                        if (!file.is_regular_file() || file.path().extension() != ".json") continue;
                        try
                        {
                            auto data = JsonArchive::Read(file.path());
                            auto name = data.at("name").get<std::string>();
                            const auto key = JsonArchive::ProfileKey(name);
                            if (file.path().stem().string() == key && data.at("version") == 1 && data.at("commands").is_object()) updated.emplace_back(name, key);
                        } catch (const std::exception&) {}
                    }
                    std::ranges::sort(updated);
                    profiles = std::move(updated);
                    listError.clear();
                }
                catch (const std::exception& e) { listError = e.what(); }
            }
            // Perform fallible filesystem work before opening an ImGui scope.
            if (ImGui::BeginListBox("Perfis salvos"))
            {
                for (const auto& [name, key] : profiles)
                    if (ImGui::Selectable(name.c_str(), ui.selected == key)) ui.selected = key;
                ImGui::EndListBox();
            }
            if (!listError.empty()) ImGui::TextWrapped("%s", listError.c_str());
            ImGui::BeginDisabled(ui.selected.empty());
            if (ImGui::Button("Carregar perfil selecionado"))
                ui.Run([key = ui.selected] {
                    auto data = JsonArchive::Read(ProfileFolder() / (key + ".json"));
                    if (data.at("version") != 1 || !data.at("commands").is_object()) throw std::runtime_error("Formato de perfil inválido");
                    const auto profileName = data.at("name").get<std::string>();
                    JsonArchive::ProfileKey(profileName);
                    std::vector<Command*> commands;
                    for (auto& [hash, command] : Commands::GetCommands())
                        commands.push_back(command);
                    RuntimeProfile::Apply(commands, data["commands"]);
                    return "Perfil aplicado: " + profileName;
                });
            ImGui::EndDisabled();
            ImGui::Separator();
            ImGui::TextWrapped("Backup automático: mantém a versão anterior do arquivo de configurações a cada gravação. A restauração é aplicada ao reiniciar o menu.");
            if (ImGui::Button("Restaurar backup ao reiniciar"))
                ui.Run([] { Settings::RequestBackupRestore(); return std::string("Backup preparado. Reinicie o menu para restaurar as configurações."); });
            ImGui::EndDisabled();
            { std::lock_guard lock(ui.mutex); ImGui::TextWrapped("%s", ui.message.c_str()); }
        }
    }
    void DrawQuickSearch()
    {
        static std::string query;
        ImGui::SetNextItemWidth(std::max(100.f, ImGui::GetContentRegionAvail().x));
        ImGui::InputTextWithHint("##compactSearch", "Buscar no lxmenu...", &query);
        if (query.empty()) return;
        if (ImGui::BeginChild("##compactResults", ImVec2(0, 145), ImGuiChildFlags_Borders))
        {
            int count = 0;
            for (const auto& entry : BuildNavigationIndex())
            {
                if (!MatchesSearch(entry.label + " " + entry.path + " " + entry.id + " " + entry.description, query)) continue;
                ImGui::PushID(entry.id.c_str());
                const bool open = ImGui::Selectable(entry.label.c_str());
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", entry.path.c_str());
                ImGui::PopID();
                if (open)
                {
                    QuickAccess::Get().Record(entry.id);
                    entry.submenu->SetActiveCategory(entry.category);
                    UIManager::SetActiveSubmenu(entry.submenu);
                    UIManager::SetShowContentWindow(true);
                    query.clear();
                    break;
                }
                ++count;
            }
            if (!count && !query.empty()) ImGui::TextUnformatted("Nenhum resultado.");
        }
        ImGui::EndChild();
    }
    std::shared_ptr<Submenu> CreateQuickTools()
    {
        QuickAccess::Get();
        auto menu = std::make_shared<Submenu>("Central", "\xef\x80\x85");
        const char* names[] = {"Busca global", "Favoritos", "Recentes"};
        for (int mode = 0; mode < 3; ++mode)
        {
            auto category = std::make_shared<Category>(names[mode]);
            category->AddItem(std::make_shared<ImGuiItem>([mode] { DrawEntries(mode); }));
            menu->AddCategory(std::move(category));
        }
        auto profiles = std::make_shared<Category>("Perfis e backup");
        profiles->AddItem(std::make_shared<ImGuiItem>(DrawProfiles));
        menu->AddCategory(std::move(profiles));
        auto guide = std::make_shared<Category>("Guia");
        guide->AddItem(std::make_shared<ImGuiItem>([] {
            ImGui::TextWrapped("Use INSERT ou Ctrl+\\ para abrir e fechar o lxmenu. As abas originais continuam disponíveis.");
            if (ImGui::CollapsingHeader("Busca, favoritos e recentes", ImGuiTreeNodeFlags_DefaultOpen))
                ImGui::TextWrapped("Na Central, pesquise por nome, descrição ou comando. A busca aceita palavras sem acentos. Abrir leva à categoria original; opções condicionais exigem selecionar o contexto correspondente. Use + Favorito para salvar um acesso. Recentes reúne os últimos 20 comandos chamados ou alterados e as áreas abertas pela busca.");
            if (ImGui::CollapsingHeader("Perfis e backup"))
                ImGui::TextWrapped("Dê um nome e salve os valores atuais. Carregar um perfil aplica suas opções pelos controles existentes. Botões de ação não são executados por perfis. O backup automático conserva a versão anterior de settings.json. Para restaurá-la, use o botão de restauração e reinicie o menu.");
            if (ImGui::CollapsingHeader("Editor de trajes"))
                ImGui::TextWrapped("Personagem > Editor de trajes reúne peças, texturas e acessórios. Desfazer alteração do traje retorna até 20 passos, incluindo aplicar arquivo e traje aleatório. O histórico é descartado se o personagem ou seu modelo mudar.");
            if (ImGui::CollapsingHeader("Interface compacta"))
                ImGui::TextWrapped("Configurações > Interface > Estilo da interface: selecione lxmenu compacto. A coluna de ícones seleciona a área, a segunda coluna seleciona a categoria e a busca superior encontra funções em todas as áreas. Passe o cursor sobre um ícone para ler o nome.");
        }));
        menu->AddCategory(std::move(guide));
        return menu;
    }
}
