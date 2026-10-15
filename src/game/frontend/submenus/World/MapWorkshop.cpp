#include "MapWorkshop.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/settings/Settings.hpp"
#include "game/backend/LocalMapPlan.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include <fstream>
#include <mutex>

namespace YimMenu::Submenus
{
    namespace
    {
        namespace Maps = LocalMapPlan;
        struct Identity
        {
            int ped{}; std::uint32_t model{}; bool online{};
            bool operator==(const Identity&) const = default;
        };
        struct View { std::vector<std::string> files; std::string status; std::size_t owned{}, pending{}; };
        std::mutex viewMutex;
        View view;
        std::atomic<bool> busy{false}, accepting{true};
        std::atomic<std::uint64_t> generation{0};
        // Native resources are accessed only by script fibers. UI reads View.
        std::vector<Maps::Owned> objects, pending;
        std::uint32_t requested{};
        std::optional<Identity> owner;

        std::optional<Identity> ReadIdentity()
        {
            if (!g_Running || NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) return {};
            const auto ped = PLAYER::PLAYER_PED_ID();
            if (!ped || !ENTITY::DOES_ENTITY_EXIST(ped) || ENTITY::IS_ENTITY_DEAD(ped, false)) return {};
            const auto model = ENTITY::GET_ENTITY_MODEL(ped);
            if (!model) return {};
            return Identity{ped, model, static_cast<bool>(NETWORK::NETWORK_IS_SESSION_ACTIVE() && NETWORK::NETWORK_IS_SESSION_STARTED())};
        }
        void Publish(std::string status = {})
        {
            std::lock_guard lock(viewMutex);
            view.owned = objects.size(); view.pending = pending.size();
            if (!status.empty()) view.status = std::move(status);
        }
        std::filesystem::path Folder()
        {
            auto folder = std::filesystem::path(Settings::GetFilePath()).parent_path() / "maps";
            std::filesystem::create_directories(folder);
            return std::filesystem::canonical(folder);
        }
        std::string Utf8(const std::filesystem::path& path)
        {
            const auto utf8 = path.u8string(); return {utf8.begin(), utf8.end()};
        }
        Maps::Plan ReadFile(const std::string& name)
        {
            if (name.empty() || name.find_first_of("/\\:") != name.npos) throw std::runtime_error("Seleção de arquivo inválida.");
            const auto folder = Folder();
            const auto file = std::filesystem::canonical(folder / std::filesystem::path(std::u8string(name.begin(), name.end())));
            if (file.parent_path() != folder || file.extension() != ".xml" || !std::filesystem::is_regular_file(file)) throw std::runtime_error("Selecione um XML na pasta maps do lxmenu.");
            std::ifstream input(file, std::ios::binary);
            if (!input) throw std::runtime_error("Não foi possível abrir o XML.");
            std::string content(Maps::MaxBytes + 1, '\0');
            input.read(content.data(), static_cast<std::streamsize>(content.size()));
            const auto bytes = input.gcount();
            if (input.bad()) throw std::runtime_error("Falha ao ler o XML.");
            content.resize(static_cast<std::size_t>(bytes));
            return Maps::Parse(content);
        }
        struct NativeBackend
        {
            std::optional<Identity> identity;
            std::uint64_t epoch{};
            bool Current() const { return accepting && generation == epoch && identity && ReadIdentity() == identity; }
            auto Now() const { return std::chrono::steady_clock::now(); }
            void Yield() const { ScriptMgr::Yield(); }
            bool ValidModel(std::uint32_t model) const
            {
                return STREAMING::IS_MODEL_IN_CDIMAGE(model) && STREAMING::IS_MODEL_VALID(model)
                    && !STREAMING::IS_MODEL_A_PED(model) && !STREAMING::IS_MODEL_A_VEHICLE(model);
            }
            bool Loaded(std::uint32_t model) const { return STREAMING::HAS_MODEL_LOADED(model); }
            void Request(std::uint32_t model) const { STREAMING::REQUEST_MODEL(model); }
            void Release(std::uint32_t model) const { if (g_Running) STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model); }
            bool Matches(const Maps::Owned& value) const
            {
                return ENTITY::DOES_ENTITY_EXIST(value.handle) && ENTITY::IS_ENTITY_AN_OBJECT(value.handle)
                    && ENTITY::GET_ENTITY_MODEL(value.handle) == value.model;
            }
            bool Remove(const Maps::Owned& value) const
            {
                if (!g_Running) return false;
                if (!Matches(value)) return true; // Original handle no longer denotes our object.
                if (NETWORK::NETWORK_GET_ENTITY_IS_NETWORKED(value.handle)) return false;
                auto handle = value.handle;
                OBJECT::DELETE_OBJECT(&handle);
                return !Matches(value);
            }
            int Create(const Maps::Placement& item) const
            {
                if (!Current()) return 0;
                // Direct local native: no network ownership requests or model bypass patches.
                // CREATE_OBJECT applies a bounding-box Z offset; Configure sets exact XML coordinates.
                return OBJECT::CREATE_OBJECT(item.model, item.x, item.y, item.z, false, false, false);
            }
            bool Configure(const Maps::Owned& value, const Maps::Placement& item) const
            {
                if (!Current() || !Matches(value) || NETWORK::NETWORK_GET_ENTITY_IS_NETWORKED(value.handle)) return false;
                ENTITY::SET_ENTITY_DYNAMIC(value.handle, item.dynamic);
                ENTITY::SET_ENTITY_HAS_GRAVITY(value.handle, item.gravity);
                ENTITY::SET_ENTITY_COLLISION(value.handle, item.collision, true);
                ENTITY::SET_ENTITY_ALPHA(value.handle, item.opacity, false);
                ENTITY::SET_ENTITY_VISIBLE(value.handle, item.visible, false);
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(value.handle, item.x, item.y, item.z, false, false, true);
                ENTITY::SET_ENTITY_ROTATION(value.handle, item.pitch, item.roll, item.yaw, 2, true);
                ENTITY::FREEZE_ENTITY_POSITION(value.handle, item.frozen);
                if (!Maps::ApplyTexture(item.textureVariation,
                    [&] { return Current() && Matches(value) && !NETWORK::NETWORK_GET_ENTITY_IS_NETWORKED(value.handle); },
                    [&] { return OBJECT::GET_OBJECT_TINT_INDEX(value.handle); },
                    [&](int variant) { OBJECT::SET_OBJECT_TINT_INDEX(value.handle, variant); })) return false;
                const auto position = ENTITY::GET_ENTITY_COORDS(value.handle, false);
                return Current() && Matches(value) && std::abs(position.x - item.x) < 0.1f
                    && std::abs(position.y - item.y) < 0.1f && std::abs(position.z - item.z) < 0.1f;
            }
        };
        void Cleanup()
        {
            NativeBackend backend;
            if (requested) { backend.Release(requested); requested = 0; }
            Maps::Cleanup(pending, backend); Maps::Cleanup(objects, backend);
            if (pending.empty() && objects.empty()) owner.reset();
            Publish();
        }
        class MapLifecycle : public LoopedCommand
        {
            void OnCall() override {}
            void OnEnable() override { accepting = true; }
            void OnDisable() override { accepting = false; ++generation; Cleanup(); }
            void OnTick() override
            {
                if (!owner) return;
                if (ReadIdentity() != owner)
                {
                    ++generation;
                    Cleanup();
                    Publish("Troca de personagem/sessão: importação cancelada e remoção dos objetos locais solicitada.");
                }
            }
        public:
            MapLifecycle() : LoopedCommand("lxmaplifecycle", "", "") { m_State = true; }
            bool ShouldSaveState() const override { return false; }
        } lifecycle;

        void Queue(std::function<void()> action)
        {
            bool expected = false;
            if (!busy.compare_exchange_strong(expected, true)) return;
            try
            {
                const auto queuedEpoch = generation.load();
                FiberPool::Push([action = std::move(action), queuedEpoch] {
                    struct Done { ~Done() { busy = false; } } done;
                    try {
                        if (accepting && g_Running && queuedEpoch == generation) action();
                        else Publish("Operação cancelada antes de executar.");
                    }
                    catch (const std::exception& error) { Publish(std::string("Não concluído: ") + error.what()); }
                    catch (...) { Publish("Não concluído: erro inesperado na importação local."); }
                });
            }
            catch (...) { busy = false; throw; }
        }
        void Refresh()
        {
            Queue([] {
                const auto folder = Folder();
                std::vector<std::string> files;
                for (const auto& entry : std::filesystem::directory_iterator(folder))
                {
                    if (files.size() >= 200) break;
                    if (entry.is_regular_file() && entry.path().extension() == ".xml"
                        && std::filesystem::canonical(entry.path()).parent_path() == folder) files.push_back(Utf8(entry.path().filename()));
                }
                std::sort(files.begin(), files.end());
                { std::lock_guard lock(viewMutex); view.files = std::move(files); }
                Publish("Pasta de mapas: " + Utf8(folder));
            });
        }
        void Load(std::string file, bool validateOnly)
        {
            const auto epoch = generation.load();
            Queue([file = std::move(file), validateOnly, epoch] {
                auto plan = ReadFile(file); // Entire XML is validated before touching the world.
                if (generation != epoch) throw std::runtime_error("Operação cancelada.");
                if (validateOnly) { Publish("XML válido: " + std::to_string(plan.objects.size()) + " objetos locais. A disponibilidade dos modelos será conferida ao carregar."); return; }
                auto identity = ReadIdentity();
                if (!identity) throw std::runtime_error("Aguarde um personagem e uma sessão estáveis.");
                if (owner && owner != identity) { ++generation; Cleanup(); throw std::runtime_error("Troca de personagem/sessão: tente novamente após a limpeza."); }
                if (!pending.empty()) throw std::runtime_error("Há objetos de uma tentativa anterior; use Remover objetos locais.");
                owner = identity;
                NativeBackend backend{identity, epoch};
                try { Maps::Import(plan, objects, pending, requested, backend); }
                catch (...) { Publish(); throw; }
                Publish("Mapa acrescentado: " + std::to_string(plan.objects.size()) + " objetos locais. Posições confirmadas.");
            });
        }
        class MapWorkshopItem : public UIItem
        {
        public:
            MapWorkshopItem() { m_SearchLabel = "Importar mapas XML Menyoo locais, validar e remover objetos"; }
            void Draw() override
            {
                View snapshot;
                { std::lock_guard lock(viewMutex); snapshot = view; }
                static std::string selected;
                ImGui::PushID("lxMaps");
                ImGui::TextWrapped("Coloque arquivos .xml na pasta maps junto às configurações do lxmenu. Importação local de objetos Menyoo: até 250 objetos e 2 MiB. Não aparece para outros jogadores.");
                ImGui::TextWrapped("Texturas de objetos: variações 1 a 15, quando o modelo confirma; 0 mantém o padrão. Não executa scripts, mudanças de ambiente, limpeza do mundo ou teleporte. Veículos, personagens e anexos são recusados nesta etapa.");
                ImGui::TextWrapped("Remova os objetos locais antes de descarregar a DLL. A limpeza após um fechamento abrupto não é confirmada.");
                ImGui::Text("Objetos locais: %zu | remoção pendente: %zu", snapshot.owned, snapshot.pending);
                ImGui::BeginDisabled(busy);
                if (ImGui::Button("Atualizar arquivos XML")) Refresh();
                if (ImGui::BeginCombo("Mapa XML", selected.empty() ? "Selecione um arquivo" : selected.c_str()))
                {
                    for (const auto& file : snapshot.files) if (ImGui::Selectable(file.c_str(), selected == file)) selected = file;
                    ImGui::EndCombo();
                }
                const bool found = std::find(snapshot.files.begin(), snapshot.files.end(), selected) != snapshot.files.end();
                ImGui::BeginDisabled(!found);
                if (ImGui::Button("Validar arquivo XML")) Load(selected, true);
                if (ImGui::Button("Acrescentar mapa local")) Load(selected, false);
                ImGui::EndDisabled();
                if (ImGui::Button("Remover objetos locais")) Queue([] { ++generation; Cleanup(); Publish(objects.empty() && pending.empty() ? "Objetos locais liberados." : "Ainda há objetos cuja remoção não foi confirmada; tente novamente."); });
                ImGui::EndDisabled();
                if (busy)
                {
                    ImGui::TextUnformatted("Processando arquivo/modelos...");
                    if (ImGui::Button("Cancelar importação")) { ++generation; }
                }
                if (!snapshot.status.empty()) ImGui::TextWrapped("%s", snapshot.status.c_str());
                ImGui::PopID();
            }
        };
    }
    std::shared_ptr<Category> BuildMapWorkshopMenu()
    {
        auto menu = std::make_shared<Category>("Mapas XML locais");
        menu->AddItem(std::make_shared<MapWorkshopItem>());
        return menu;
    }
}
