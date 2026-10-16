#include "RankEditor.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/backend/Players.hpp"
#include "game/backend/RankPlan.hpp"
#include "game/backend/LiveRankPlan.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "game/gta/Natives.hpp"
#include <atomic>
#include <exception>
#include <mutex>

namespace YimMenu::Submenus
{
    namespace
    {
        namespace Plan = RankPlan;
        struct RankView
        {
            Plan::Context context;
            Plan::Clock::time_point capturedAt{};
            std::optional<int> rank, rp;
        };
        Plan::Context ReadRankContext()
        {
            Plan::Context result;
            if (!g_Running) return result;
            if (!NETWORK::NETWORK_IS_SESSION_ACTIVE() || !NETWORK::NETWORK_IS_SESSION_STARTED())
            { result.availability = Plan::Availability::Offline; return result; }
            if (NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
            { result.availability = Plan::Availability::Transition; return result; }
            if (SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("freemode"_J) < 1)
            { result.availability = Plan::Availability::NoFreemode; return result; }
            const auto player = PLAYER::PLAYER_ID();
            const auto ped = PLAYER::PLAYER_PED_ID();
            if (player < 0 || player >= 32 || !ped || !PLAYER::IS_PLAYER_PLAYING(player)
                || !ENTITY::DOES_ENTITY_EXIST(ped) || !ENTITY::IS_ENTITY_A_PED(ped)
                || ENTITY::IS_ENTITY_DEAD(ped, false) || PED::IS_PED_DEAD_OR_DYING(ped, true))
            { result.availability = Plan::Availability::NoPed; return result; }
            const auto model = ENTITY::GET_ENTITY_MODEL(ped);
            if (!model || !STREAMING::IS_MODEL_A_PED(model))
            { result.availability = Plan::Availability::NoPed; return result; }
            int character = -1;
            if (!STATS::STAT_GET_INT("MPPLY_LAST_MP_CHAR"_J, &character, -1))
            { result.availability = Plan::Availability::CharacterReadFailed; return result; }
            if (character != 0 && character != 1)
            { result.availability = Plan::Availability::InvalidCharacter; return result; }
            const auto players = YimMenu::Players::GetInfoSnapshot();
            if (!players)
            { result.availability = Plan::Availability::NoIdentity; return result; }
            for (const auto& info : *players)
            {
                if (!info.local || !info.identity || info.identity.slot != player || !info.identity.rid
                    || !YimMenu::Players::Resolve(info.identity).GetHandle()) continue;
                result.identity = {player, character, ped, model, info.identity.rid, info.identity.epoch, info.identity.generation};
                result.availability = Plan::Availability::Ready;
                return result;
            }
            result.availability = Plan::Availability::NoIdentity;
            return result;
        }
        RankView CaptureRankView()
        {
            RankView view;
            view.context = ReadRankContext();
            view.capturedAt = Plan::Clock::now();
            if (!view.context.Valid()) return view;
            const bool first = view.context.identity.character == 0;
            int value = 0;
            if (STATS::STAT_GET_INT(first ? "MP0_CHAR_RANK_FM"_J : "MP1_CHAR_RANK_FM"_J, &value, -1) && value > 0) view.rank = value;
            if (STATS::STAT_GET_INT(first ? "MP0_CHAR_XP_FM"_J : "MP1_CHAR_XP_FM"_J, &value, -1) && value >= 0) view.rp = value;
            return view;
        }
        struct RankNativeBackend
        {
            auto Now() const { return Plan::Clock::now(); }
            Plan::Context Read() const { return ReadRankContext(); }
            bool Write(joaat_t stat, int rp, bool save) const { return STATS::STAT_SET_INT(stat, rp, save); }
        };
        struct LiveRankNativeBackend : RankNativeBackend
        {
            mutable std::optional<LiveRankPlan::Values> firstValues, lastValues;
            mutable int samples = 0;
            mutable bool writeAttempted = false, writeAccepted = false;
            mutable Plan::Availability lastAvailability = Plan::Availability::Unavailable;
            Plan::Context Read() const
            {
                auto context = RankNativeBackend::Read();
                lastAvailability = context.availability;
                return context;
            }
            bool Write(joaat_t stat, int rp, bool save) const
            {
                writeAttempted = true;
                writeAccepted = RankNativeBackend::Write(stat, rp, save);
                return writeAccepted;
            }
            auto ValuesFor(const Plan::Identity& target) const -> std::optional<LiveRankPlan::Values>
            {
                ++samples;
                const auto view = CaptureRankView();
                if (!view.context.Valid() || view.context.identity != target || !view.rank || !view.rp) return {};
                const auto players = YimMenu::Players::GetInfoSnapshot();
                if (!players) return {};
                for (const auto& info : *players)
                {
                    if (!info.local || info.identity.slot != target.player || info.identity.rid != target.rid
                        || info.identity.epoch != target.epoch || info.identity.generation != target.generation) continue;
                    auto player = YimMenu::Players::Resolve(info.identity);
                    if (!player.GetHandle()) return {};
                    auto values = LiveRankPlan::Values{*view.rank, *view.rp, player.GetRank(), player.GetRP()};
                    if (!firstValues) firstValues = values;
                    lastValues = values;
                    return values;
                }
                return {};
            }
            void Yield() const { ScriptMgr::Yield(); }
            void LogResult(const Plan::Request& request, LiveRankPlan::Result result) const
            {
                const auto before = firstValues.value_or(LiveRankPlan::Values{-1,-1,-1,-1});
                const auto last = lastValues.value_or(LiveRankPlan::Values{-1,-1,-1,-1});
                LOGF(INFO, "[lxmenu rank] mode=live character={} requested_rank={} requested_rp={} result={} write_attempted={} native_accepted={} samples={} availability={} first_values_available={} first_stat_rank={} first_stat_rp={} first_session_rank={} first_session_rp={} last_values_available={} last_stat_rank={} last_stat_rp={} last_session_rank={} last_session_rp={} cloud_persistence=not_verified",
                    request.target.character, request.rank, request.rp, LiveRankPlan::ResultName(result),
                    writeAttempted, writeAccepted, samples, static_cast<int>(lastAvailability), firstValues.has_value(),
                    before.statsRank, before.statsRP, before.sessionRank, before.sessionRP, lastValues.has_value(),
                    last.statsRank, last.statsRP, last.sessionRank, last.sessionRP);
            }
        };
        std::string LiveResultMessage(LiveRankPlan::Result result)
        {
            using Result = LiveRankPlan::Result;
            switch (result)
            {
            case Result::Observed: return "Nível e RP conferem nas estatísticas e no estado ativo da sessão, sem trocar de sessão. Isso não confirma o salvamento na conta.";
            case Result::NotObserved: return "O GTA aceitou a gravação de RP, mas a atualização do nível ativo não foi confirmada no prazo. Nenhuma troca de sessão ou repetição foi feita.";
            case Result::InterruptedAfterWrite: return "A gravação de RP foi enviada, mas o personagem ou a sessão mudou durante a conferência. O resultado ficou sem confirmação; nenhuma outra gravação foi feita.";
            case Result::NativeRejected: return "O GTA recusou a gravação de RP ativo. Nenhum pedido diferido foi enviado.";
            case Result::Unavailable: return "Não foi possível conferir as estatísticas e o nível ativo do personagem. Nenhuma gravação foi enviada.";
            case Result::TargetChanged: return "O personagem, a conta ou a sessão mudou. Atualize a leitura; nenhuma gravação foi enviada.";
            case Result::Expired: return "A leitura expirou. Atualize o personagem antes de aplicar agora.";
            default: return "Pedido inválido. Escolha um nível entre 1 e 8000.";
            }
        }
        std::string ResultMessage(Plan::Result result, const Plan::Request& request)
        {
            switch (result)
            {
            case Plan::Result::Accepted:
                return "Pedido de nível " + std::to_string(request.rank) + " (" + std::to_string(request.rp)
                    + " RP) aceito pela nativa para o personagem " + std::to_string(request.target.character + 1)
                    + ". Este caminho registra um pedido diferido e não atualiza imediatamente o nível da sessão."
                    + " O processamento do nível e o salvamento ainda dependem do GTA; confira o resultado no jogo.";
            case Plan::Result::InvalidRequest: return "Pedido inválido. Escolha um nível entre 1 e 8000 e atualize a leitura.";
            case Plan::Result::Expired: return "A leitura do personagem expirou. Atualize antes de aplicar o nível.";
            case Plan::Result::ContextUnavailable: return "O personagem online está indisponível ou em transição. Aguarde e atualize a leitura.";
            case Plan::Result::TargetChanged: return "O personagem, a conta ou a sessão mudou depois da leitura. Atualize e confira o destino.";
            case Plan::Result::NativeRejected: return "O GTA recusou a gravação do pedido de nível. Atualize a leitura antes de tentar novamente.";
            }
            return "Não foi possível executar o pedido de nível.";
        }
        const char* AvailabilityMessage(Plan::Availability availability)
        {
            switch (availability)
            {
            case Plan::Availability::Offline: return "Entre no GTA Online para ler o personagem ativo.";
            case Plan::Availability::Transition: return "Aguarde o fim da transição ou troca de personagem.";
            case Plan::Availability::CharacterReadFailed: return "O GTA não retornou o índice do personagem ativo. Nenhum personagem foi escolhido por padrão.";
            case Plan::Availability::InvalidCharacter: return "O índice do personagem ativo está fora de 0 ou 1. Aguarde e atualize.";
            case Plan::Availability::NoPed: return "Aguarde seu personagem estar disponível no jogo.";
            case Plan::Availability::NoIdentity: return "A identidade local ainda não está disponível. Atualize a leitura.";
            case Plan::Availability::NoFreemode: return "Aguarde o carregamento do modo livre para enviar o pedido de nível.";
            default: return "Atualize a leitura para identificar o personagem ativo.";
            }
        }
        struct RankEditorState
        {
            std::mutex mutex;
            std::atomic<bool> busy{false};
            RankView view;
            std::string message;
            void Queue(std::optional<Plan::Request> request = {}, bool live = false)
            {
                if (busy.exchange(true)) return;
                try
                {
                    FiberPool::Push([this, request, live] {
                        struct Complete { std::atomic<bool>& busy; ~Complete() { busy = false; } } complete{busy};
                        RankView next;
                        std::string result;
                        try
                        {
                            if (request)
                            {
                                if (live)
                                {
                                    LiveRankNativeBackend backend;
                                    const auto outcome = LiveRankPlan::Execute(*request, backend);
                                    backend.LogResult(*request, outcome);
                                    result = LiveResultMessage(outcome);
                                }
                                else
                                {
                                    RankNativeBackend backend;
                                    result = ResultMessage(Plan::Execute(*request, backend), *request);
                                }
                            }
                            next = CaptureRankView();
                        }
                        catch (const std::exception& e) { result = e.what(); }
                        std::lock_guard lock(mutex);
                        view = std::move(next);
                        if (!result.empty()) message = std::move(result);
                    });
                }
                catch (const std::exception& e)
                {
                    { std::lock_guard lock(mutex); message = e.what(); }
                    busy = false;
                }
            }
        };
        void DrawRankEditor()
        {
            static RankEditorState state;
            static int desiredRank = 120;
            static Plan::Clock::time_point nextRefresh{};
            const auto now = Plan::Clock::now();
            if (now >= nextRefresh && !state.busy)
            {
                nextRefresh = now + std::chrono::seconds(1);
                state.Queue();
            }
            RankView view;
            std::string message;
            { std::lock_guard lock(state.mutex); view = state.view; message = state.message; }
            ImGui::TextWrapped("Escolha o nível do personagem local ativo. Aplicar registra um único pedido diferido de RP; este método não altera o nível imediatamente.");
            ImGui::BeginDisabled(state.busy);
            if (ImGui::Button("Atualizar personagem e nível")) state.Queue();
            if (view.context.Valid())
            {
                ImGui::Text("Personagem ativo: %d", view.context.identity.character + 1);
                if (view.rank) ImGui::Text("Nível lido no jogo: %d", *view.rank);
                else ImGui::TextUnformatted("Nível atual: leitura indisponível.");
                if (view.rp) ImGui::Text("RP lido no jogo: %d", *view.rp);
                else ImGui::TextUnformatted("RP atual: leitura indisponível.");
            }
            else ImGui::TextWrapped("%s", AvailabilityMessage(view.context.availability));
            ImGui::InputInt("Nível desejado (1 a 8000)", &desiredRank, 1, 100);
            const auto rp = Plan::RPForRank(desiredRank);
            if (rp) ImGui::Text("RP correspondente ao nível: %d", *rp);
            else ImGui::TextWrapped("Informe um nível inteiro entre 1 e 8000.");
            const bool ready = view.context.Valid() && rp && Plan::Fresh(view.capturedAt, now);
            ImGui::BeginDisabled(!ready);
            if (ImGui::Button("Aplicar nível ao personagem ativo"))
                if (const auto request = Plan::Prepare(view.context, desiredRank, view.capturedAt)) state.Queue(*request);
            if (ImGui::Button("Tentar aplicar nesta sessão (experimental)"))
                if (const auto request = Plan::Prepare(view.context, desiredRank, view.capturedAt)) state.Queue(*request, true);
            ImGui::EndDisabled();
            ImGui::EndDisabled();
            ImGui::TextWrapped("A tentativa nesta sessão grava RP ativo uma vez e confere estatísticas e estado da sessão por até dois segundos. A compatibilidade e o salvamento ainda precisam de teste no GTA; não troca de sessão automaticamente.");
            ImGui::TextWrapped("O GTA ainda precisa processar o pedido; trocar de sessão pode ser necessário. A aceitação pela nativa não confirma o novo nível nem sua persistência. Confira no jogo antes de enviar outro pedido.");
            if (state.busy) ImGui::TextUnformatted("Lendo o personagem ou enviando o pedido...");
            if (!message.empty()) ImGui::TextWrapped("%s", message.c_str());
        }
        class RankEditorItem final : public UIItem
        {
        public:
            RankEditorItem() { m_SearchLabel = "Definir nível local e RP do personagem ativo"; }
            void Draw() override { DrawRankEditor(); }
        };
    }
    std::shared_ptr<Category> BuildRankEditorMenu()
    {
        auto category = std::make_shared<Category>("Nível do personagem");
        category->AddItem(std::make_shared<RankEditorItem>());
        return category;
    }
}
