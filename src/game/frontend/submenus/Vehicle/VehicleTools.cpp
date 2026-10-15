#include "VehicleTools.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/OrderedCallbacks.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/VehicleToolRequest.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include <cmath>
#include <mutex>

namespace YimMenu::Submenus
{
    namespace
    {
        namespace Tools = VehicleToolRequest;
        constexpr const char* doorNames[] = {"Porta 1", "Porta 2", "Porta 3", "Porta 4", "Capô", "Porta-malas"};
        constexpr const char* windowNames[] = {"Dianteiro esquerdo", "Dianteiro direito", "Traseiro esquerdo", "Traseiro direito"};
        constexpr const char* windowBones[] = {"window_lf", "window_rf", "window_lr", "window_rr"};

        struct Snapshot
        {
            Tools::Context context;
            Tools::Clock::time_point capturedAt{};
            bool engine = false;
            int lock = 0;
            std::array<int, Tools::MaxSeats> occupants{}; // 0 free, 1 local, 2 player, 3 NPC, 4 reserved
        };
        std::mutex g_VehicleToolsMutex;
        Snapshot g_VehicleToolsSnapshot;
        std::atomic<bool> g_VehicleToolsRefreshPending{false};
        OrderedCallbacks g_VehicleToolsActions;

        bool HasLocalControl(int entity)
        {
            return !NETWORK::NETWORK_GET_ENTITY_IS_NETWORKED(entity) || NETWORK::NETWORK_HAS_CONTROL_OF_ENTITY(entity);
        }

        Tools::Context ReadContext()
        {
            Tools::Context current;
            if (!g_Running) return current;
            current.transitioning = NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS();
            if (current.transitioning) return current;
            const int ped = PLAYER::PLAYER_PED_ID();
            if (!ped || !ENTITY::DOES_ENTITY_EXIST(ped) || ENTITY::IS_ENTITY_DEAD(ped, false)
                || !PED::IS_PED_SITTING_IN_ANY_VEHICLE(ped) || PED::IS_PED_GETTING_INTO_A_VEHICLE(ped)
                || PED::IS_PED_JUMPING_OUT_OF_VEHICLE(ped)) return current;
            const int vehicle = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            if (!vehicle || !ENTITY::DOES_ENTITY_EXIST(vehicle) || !ENTITY::IS_ENTITY_A_VEHICLE(vehicle)
                || ENTITY::IS_ENTITY_DEAD(vehicle, false) || !PED::IS_PED_SITTING_IN_VEHICLE(ped, vehicle)) return current;
            current.identity = {ped, ENTITY::GET_ENTITY_MODEL(ped), vehicle, ENTITY::GET_ENTITY_MODEL(vehicle)};
            if (!current.identity.Valid() || !STREAMING::IS_MODEL_A_VEHICLE(current.identity.vehicleModel)) return current;
            current.available = true;
            current.pedControl = HasLocalControl(ped);
            current.vehicleControl = HasLocalControl(vehicle);
            current.driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle, -1, false) == ped;
            const float speed = ENTITY::GET_ENTITY_SPEED(vehicle);
            current.stationary = std::isfinite(speed) && speed >= 0.0f && speed <= 0.5f && !ENTITY::IS_ENTITY_IN_AIR(vehicle);
            current.convertible = VEHICLE::IS_VEHICLE_A_CONVERTIBLE(vehicle, false);
            if (current.convertible) current.roofState = VEHICLE::GET_CONVERTIBLE_ROOF_STATE(vehicle);
            current.seats = VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(current.identity.vehicleModel);
            if (current.seats < 1 || current.seats > Tools::MaxSeats) current.seats = 0;
            for (int seat = -1; Tools::ValidSeat(seat, current.seats); ++seat)
                current.freeSeats[seat + 1] = VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle, seat, false) == 0
                    && VEHICLE::IS_VEHICLE_SEAT_FREE(vehicle, seat, true);
            for (int door = 0; door < Tools::DoorCount; ++door)
                current.doors[door] = VEHICLE::GET_IS_DOOR_VALID(vehicle, door) && !VEHICLE::IS_VEHICLE_DOOR_DAMAGED(vehicle, door)
                    && VEHICLE::GET_PED_USING_VEHICLE_DOOR(vehicle, door) == 0;
            for (int window = 0; window < Tools::WindowCount; ++window)
                current.windows[window] = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(vehicle, windowBones[window]) != -1
                    && VEHICLE::IS_VEHICLE_WINDOW_INTACT(vehicle, window);
            return current;
        }

        void RefreshSnapshot()
        {
            Snapshot next;
            next.context = ReadContext();
            next.capturedAt = Tools::Clock::now();
            if (next.context.available)
            {
                const int vehicle = next.context.identity.vehicle;
                next.engine = VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(vehicle);
                next.lock = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(vehicle);
                for (int seat = -1; Tools::ValidSeat(seat, next.context.seats); ++seat)
                {
                    const int occupant = VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle, seat, false);
                    next.occupants[seat + 1] = occupant == next.context.identity.ped ? 1
                        : occupant ? (PED::IS_PED_A_PLAYER(occupant) ? 2 : 3)
                        : (next.context.freeSeats[seat + 1] ? 0 : 4);
                }
            }
            std::lock_guard lock(g_VehicleToolsMutex);
            g_VehicleToolsSnapshot = std::move(next);
        }

        void QueueRefresh()
        {
            if (g_VehicleToolsRefreshPending.exchange(true)) return;
            FiberPool::Push([] {
                struct Complete { ~Complete() { g_VehicleToolsRefreshPending = false; } } complete;
                if (g_Running) RefreshSnapshot();
            });
        }

        void Warn(Tools::Rejection rejection)
        {
            const char* message = "O veículo ou personagem mudou. Atualize e tente novamente.";
            switch (rejection)
            {
            case Tools::Rejection::Expired: message = "A leitura expirou. Aguarde a atualização e tente novamente."; break;
            case Tools::Rejection::Unavailable: message = "Entre em um veículo e aguarde o fim da transição."; break;
            case Tools::Rejection::Control: message = "O controle local do personagem e do veículo é necessário."; break;
            case Tools::Rejection::Driver: message = "Assuma o banco do motorista para alterar o veículo."; break;
            case Tools::Rejection::Index: message = "Esse índice de assento ou peça não existe neste veículo."; break;
            case Tools::Rejection::UnavailablePart: message = "A porta ou o vidro está ausente, danificado ou em uso."; break;
            case Tools::Rejection::Occupied: message = "O assento está ocupado ou reservado por uma tarefa de entrada."; break;
            case Tools::Rejection::Moving: message = "Pare o veículo no chão antes de trocar de assento ou mover a capota."; break;
            case Tools::Rejection::Roof: message = "Este veículo não tem capota conversível animada."; break;
            case Tools::Rejection::RoofBusy: message = "A capota está em movimento ou indisponível. Aguarde antes de tentar novamente."; break;
            case Tools::Rejection::UnknownAction: message = "Ação de veículo inválida."; break;
            default: break;
            }
            Notifications::Show("Utilitários do veículo", message, NotificationType::Warning);
        }

        void Dispatch(const Tools::Request& request)
        {
            const int vehicle = request.target.vehicle;
            switch (request.action)
            {
            case Tools::Action::Seat: PED::SET_PED_INTO_VEHICLE(request.target.ped, vehicle, request.index); break;
            case Tools::Action::OpenDoor: VEHICLE::SET_VEHICLE_DOOR_OPEN(vehicle, request.index, false, false); break;
            case Tools::Action::CloseDoor: VEHICLE::SET_VEHICLE_DOOR_SHUT(vehicle, request.index, false); break;
            case Tools::Action::LowerWindow: VEHICLE::ROLL_DOWN_WINDOW(vehicle, request.index); break;
            case Tools::Action::RaiseWindow: VEHICLE::ROLL_UP_WINDOW(vehicle, request.index); break;
            // Keep auto-start enabled: these are single actions, not a permanent
            // engine override. Aircraft rotor behavior remains game-dependent.
            case Tools::Action::EngineOn: VEHICLE::SET_VEHICLE_ENGINE_ON(vehicle, true, true, false); break;
            case Tools::Action::EngineOff: VEHICLE::SET_VEHICLE_ENGINE_ON(vehicle, false, true, false); break;
            case Tools::Action::LightsAuto: VEHICLE::SET_VEHICLE_LIGHTS(vehicle, 0); break;
            case Tools::Action::LightsOn: VEHICLE::SET_VEHICLE_LIGHTS(vehicle, 3); break;
            case Tools::Action::LightsOff: VEHICLE::SET_VEHICLE_LIGHTS(vehicle, 4); break;
            case Tools::Action::InteriorOn: VEHICLE::SET_VEHICLE_INTERIORLIGHT(vehicle, true); break;
            case Tools::Action::InteriorOff: VEHICLE::SET_VEHICLE_INTERIORLIGHT(vehicle, false); break;
            case Tools::Action::Lock: VEHICLE::SET_VEHICLE_DOORS_LOCKED(vehicle, 2); break;
            case Tools::Action::Unlock: VEHICLE::SET_VEHICLE_DOORS_LOCKED(vehicle, 1); break;
            case Tools::Action::Clean: VEHICLE::SET_VEHICLE_DIRT_LEVEL(vehicle, 0.0f); break;
            case Tools::Action::LowerRoof: VEHICLE::LOWER_CONVERTIBLE_ROOF(vehicle, false); break;
            case Tools::Action::RaiseRoof: VEHICLE::RAISE_CONVERTIBLE_ROOF(vehicle, false); break;
            }
        }

        void QueueAction(const Snapshot& snapshot, Tools::Action action, int index = 0)
        {
            const Tools::Request request{snapshot.context.identity, action, index, snapshot.capturedAt};
            // Capture the clicked target and value. No GUI state is read by the
            // script fiber, and a later vehicle selection cannot retarget it.
            if (g_VehicleToolsActions.Push([request] {
                if (!g_Running) return;
                const auto current = ReadContext();
                const auto result = Tools::Execute(request, current, Tools::Clock::now(), Dispatch);
                if (result != Tools::Rejection::None) Warn(result);
                RefreshSnapshot();
            })) FiberPool::Push([] { g_VehicleToolsActions.Drain(); });
        }

        void DrawTools()
        {
            static Tools::Clock::time_point nextRefresh{}; // render thread only
            const auto now = Tools::Clock::now();
            if (now >= nextRefresh) { QueueRefresh(); nextRefresh = now + 250ms; }
            Snapshot snapshot;
            { std::lock_guard lock(g_VehicleToolsMutex); snapshot = g_VehicleToolsSnapshot; }
            const auto& current = snapshot.context;
            if (ImGui::Button("Atualizar utilitários")) QueueRefresh();
            if (!current.available || !Tools::Fresh(snapshot.capturedAt, now))
            {
                ImGui::TextWrapped("Entre em um veículo e aguarde a atualização. Durante transições os controles ficam indisponíveis.");
                return;
            }
            ImGui::Text("Motor: %s | Trava: %s", snapshot.engine ? "ligado" : "desligado",
                snapshot.lock == 0 ? "padrão" : snapshot.lock == 1 ? "destravado" : "travado / especial");
            ImGui::TextWrapped("As ações usam somente o veículo atual. O jogo pode alterar novamente os estados depois do comando.");
            const bool hasControl = current.pedControl && current.vehicleControl;
            if (!hasControl) ImGui::TextWrapped("Aguarde o controle local do veículo. Nenhuma posse de outro jogador será solicitada.");
            if (!current.driver) ImGui::TextWrapped("Alterações do veículo exigem o banco do motorista.");

            ImGui::SeparatorText("Motor, luzes e limpeza");
            ImGui::BeginDisabled(!hasControl || !current.driver);
            if (ImGui::Button("Ligar motor")) QueueAction(snapshot, Tools::Action::EngineOn);
            ImGui::SameLine();
            if (ImGui::Button("Desligar motor")) QueueAction(snapshot, Tools::Action::EngineOff);
            if (ImGui::Button("Faróis: automático")) QueueAction(snapshot, Tools::Action::LightsAuto);
            ImGui::SameLine();
            if (ImGui::Button("Acender faróis")) QueueAction(snapshot, Tools::Action::LightsOn);
            ImGui::SameLine();
            if (ImGui::Button("Apagar faróis")) QueueAction(snapshot, Tools::Action::LightsOff);
            if (ImGui::Button("Acender luz interna")) QueueAction(snapshot, Tools::Action::InteriorOn);
            ImGui::SameLine();
            if (ImGui::Button("Apagar luz interna")) QueueAction(snapshot, Tools::Action::InteriorOff);
            if (ImGui::Button("Travar portas")) QueueAction(snapshot, Tools::Action::Lock);
            ImGui::SameLine();
            if (ImGui::Button("Destravar portas")) QueueAction(snapshot, Tools::Action::Unlock);
            ImGui::SameLine();
            if (ImGui::Button("Limpar sujeira")) QueueAction(snapshot, Tools::Action::Clean);

            ImGui::SeparatorText("Portas e tampas");
            ImGui::TextWrapped("Portas numeradas seguem os índices do modelo. Peças ausentes, danificadas ou em uso ficam indisponíveis.");
            if (ImGui::Button("Abrir todas as portas"))
                for (int door = 0; door < Tools::DoorCount; ++door)
                    if (current.doors[door]) QueueAction(snapshot, Tools::Action::OpenDoor, door);
            ImGui::SameLine();
            if (ImGui::Button("Fechar todas as portas"))
                for (int door = 0; door < Tools::DoorCount; ++door)
                    if (current.doors[door]) QueueAction(snapshot, Tools::Action::CloseDoor, door);
            for (int door = 0; door < Tools::DoorCount; ++door)
            {
                ImGui::PushID(door);
                ImGui::TextUnformatted(doorNames[door]); ImGui::SameLine();
                ImGui::BeginDisabled(!current.doors[door]);
                if (ImGui::Button("Abrir##porta")) QueueAction(snapshot, Tools::Action::OpenDoor, door);
                ImGui::SameLine();
                if (ImGui::Button("Fechar##porta")) QueueAction(snapshot, Tools::Action::CloseDoor, door);
                ImGui::EndDisabled();
                ImGui::PopID();
            }
            ImGui::SeparatorText("Vidros laterais");
            if (ImGui::Button("Baixar todos os vidros"))
                for (int window = 0; window < Tools::WindowCount; ++window)
                    if (current.windows[window]) QueueAction(snapshot, Tools::Action::LowerWindow, window);
            ImGui::SameLine();
            if (ImGui::Button("Subir todos os vidros"))
                for (int window = 0; window < Tools::WindowCount; ++window)
                    if (current.windows[window]) QueueAction(snapshot, Tools::Action::RaiseWindow, window);
            for (int window = 0; window < Tools::WindowCount; ++window)
            {
                ImGui::PushID(window + 100);
                ImGui::TextUnformatted(windowNames[window]); ImGui::SameLine();
                ImGui::BeginDisabled(!current.windows[window]);
                if (ImGui::Button("Baixar##vidro")) QueueAction(snapshot, Tools::Action::LowerWindow, window);
                ImGui::SameLine();
                if (ImGui::Button("Subir##vidro")) QueueAction(snapshot, Tools::Action::RaiseWindow, window);
                ImGui::EndDisabled();
                ImGui::PopID();
            }
            if (current.convertible)
            {
                ImGui::SeparatorText("Capota conversível");
                ImGui::Text("Estado da capota: %s", current.roofState == 0 ? "fechada" : current.roofState == 1 ? "abrindo"
                    : current.roofState == 2 ? "aberta" : current.roofState == 3 || current.roofState == 4 ? "fechando" : "indisponível");
                ImGui::BeginDisabled(!current.stationary || (current.roofState != 0 && current.roofState != 2));
                if (ImGui::Button("Abrir capota")) QueueAction(snapshot, Tools::Action::LowerRoof);
                ImGui::SameLine();
                if (ImGui::Button("Fechar capota")) QueueAction(snapshot, Tools::Action::RaiseRoof);
                ImGui::EndDisabled();
            }
            ImGui::EndDisabled();

            ImGui::SeparatorText("Assentos");
            ImGui::TextWrapped("Pare no chão para mudar somente seu personagem para um assento vazio. Assentos ocupados ou reservados ficam indisponíveis.");
            if (!current.seats) ImGui::TextUnformatted("Quantidade de assentos indisponível para este modelo.");
            static constexpr const char* occupantLabels[] = {"Livre", "Você", "Jogador", "NPC", "Reservado"};
            for (int seat = -1; Tools::ValidSeat(seat, current.seats); ++seat)
            {
                ImGui::PushID(seat + 200);
                if (seat == -1) ImGui::Text("Motorista: %s", occupantLabels[snapshot.occupants[seat + 1]]);
                else ImGui::Text("Passageiro %d: %s", seat + 1, occupantLabels[snapshot.occupants[seat + 1]]);
                ImGui::SameLine();
                ImGui::BeginDisabled(!hasControl || !current.stationary || !current.freeSeats[seat + 1]);
                if (ImGui::Button("Ocupar assento")) QueueAction(snapshot, Tools::Action::Seat, seat);
                ImGui::EndDisabled();
                ImGui::PopID();
            }
        }

        class ToolsPanel : public ImGuiItem
        {
        public:
            ToolsPanel() : ImGuiItem(DrawTools)
            {
                m_SearchLabel = "Utilitários do veículo: assentos portas vidros motor faróis luz interna capota limpeza travas";
            }
        };
    }

    std::shared_ptr<Category> BuildVehicleToolsMenu()
    {
        auto category = std::make_shared<Category>("Utilitários do veículo");
        category->AddItem(std::make_shared<ToolsPanel>());
        return category;
    }
}
