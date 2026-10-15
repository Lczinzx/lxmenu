#include "Animations.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/OrderedCallbacks.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/AnimationRequest.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include <optional>
#include <utility>

namespace YimMenu::Submenus
{
    namespace
    {
        struct AnimationPreset
        {
            const char* label;
            const char* dictionary;
            const char* clip;
        };
        constexpr AnimationPreset animationPresets[] = {
            {"Acenar", "friends@frj@ig_1", "wave_a"},
            {"Saudação militar", "anim@mp_player_intuppersalute", "idle_a"},
            {"Bater palmas", "amb@world_human_cheering@male_a", "base"},
            {"Polegar para cima", "anim@mp_player_intupperthumbs_up", "idle_a"},
            {"Facepalm", "anim@mp_player_intupperface_palm", "idle_a"},
        };
        struct ScenarioPreset { const char* label; const char* name; };
        constexpr ScenarioPreset scenarioPresets[] = {
            {"Beber café", "WORLD_HUMAN_AA_COFFEE"},
            {"Mexer no celular", "WORLD_HUMAN_STAND_MOBILE"},
            {"Prancheta", "WORLD_HUMAN_CLIPBOARD"},
            {"Alongamento / ioga", "WORLD_HUMAN_YOGA"},
            {"Flexões", "WORLD_HUMAN_PUSH_UPS"},
            {"Abdominais", "WORLD_HUMAN_SIT_UPS"},
            {"Músico de rua", "WORLD_HUMAN_MUSICIAN"},
        };

        struct Playback
        {
            AnimationRequest::PedIdentity ped;
            std::string dictionary;
            std::string clip;
            std::string scenario;
            AnimationRequest::DictionaryLease lease;
            std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now();
        };
        std::atomic<std::uint64_t> g_LxAnimationGeneration{0};
        std::atomic<bool> g_LxAnimationAccepting{true};
        // Accessed only by the game script fibers.
        std::optional<Playback> g_LxPlayback;
        AnimationRequest::DictionaryLease* g_LxPendingDictionaryLease = nullptr;
        OrderedCallbacks g_LxAnimationActions;

        void QueueAction(std::function<void()> action)
        {
            // Serialize yielding loads: a replacement cannot accidentally borrow
            // a dictionary whose cancelled predecessor is about to release it.
            if (g_LxAnimationActions.Push(std::move(action)))
                FiberPool::Push([] { g_LxAnimationActions.Drain(); });
        }

        std::optional<AnimationRequest::PedIdentity> LocalPedIdentity()
        {
            auto ped = Self::GetPed();
            if (!ped || !ped.IsValid()) return std::nullopt;
            return AnimationRequest::PedIdentity{ped.GetHandle(), ped.GetModel()};
        }

        bool IsCurrentPed(const AnimationRequest::PedIdentity& expected)
        {
            const auto current = LocalPedIdentity();
            return current && expected.Matches(current->handle, current->model)
                && ENTITY::DOES_ENTITY_EXIST(expected.handle)
                && !ENTITY::IS_ENTITY_DEAD(expected.handle, false);
        }

        void StopOwnedPlayback()
        {
            if (!g_LxPlayback) return;
            // Moving out keeps the lease alive through STOP_ANIM_TASK. Its
            // destructor still releases it when the original ped disappeared.
            const auto playback = std::exchange(g_LxPlayback, std::nullopt);
            if (!IsCurrentPed(playback->ped)) return;
            if (!playback->scenario.empty())
            {
                if (PED::IS_PED_USING_SCENARIO(playback->ped.handle, playback->scenario.c_str()))
                    TASK::CLEAR_PED_TASKS(playback->ped.handle);
            }
            else
                TASK::STOP_ANIM_TASK(playback->ped.handle, playback->dictionary.c_str(), playback->clip.c_str(), -4.0f);
        }

        class AnimationLifecycle : public LoopedCommand
        {
            void OnCall() override {} // Internal service, not a user toggle.
            void OnEnable() override { g_LxAnimationAccepting = true; }
            void OnTick() override
            {
                if (!g_LxPlayback) return;
                if (!IsCurrentPed(g_LxPlayback->ped)) { g_LxPlayback.reset(); return; }
                // Native task assignment need not become observable in the same
                // tick. After this short grace period a finished/interrupted task
                // releases its lease without clearing any newer game tasks.
                if (std::chrono::steady_clock::now() - g_LxPlayback->started < 250ms) return;
                const auto& playback = *g_LxPlayback;
                const bool playing = playback.scenario.empty()
                    ? ENTITY::IS_ENTITY_PLAYING_ANIM(playback.ped.handle, playback.dictionary.c_str(), playback.clip.c_str(), 3)
                    : PED::IS_PED_USING_SCENARIO(playback.ped.handle, playback.scenario.c_str());
                if (!playing) g_LxPlayback.reset();
            }
            void OnDisable() override
            {
                g_LxAnimationAccepting = false;
                ++g_LxAnimationGeneration;
                if (g_LxPendingDictionaryLease) g_LxPendingDictionaryLease->Reset();
                StopOwnedPlayback();
            }
        public:
            AnimationLifecycle() : LoopedCommand("lxanimationlifecycle", "", "") { m_State = true; }
            bool ShouldSaveState() const override { return false; }
        } g_LxAnimationLifecycle;

        void Warn(std::string_view message)
        {
            Notifications::Show("Animações", std::string(message), NotificationType::Warning);
        }

        void QueueAnimation(std::string dictionary, std::string clip, int seconds, bool loop, bool upperBody, bool movement)
        {
            const auto generation = ++g_LxAnimationGeneration;
            QueueAction([dictionary = std::move(dictionary), clip = std::move(clip), seconds, loop, upperBody, movement, generation] {
                if (generation != g_LxAnimationGeneration || !g_Running || !g_LxAnimationAccepting) return;
                if (!AnimationRequest::ValidIdentifier(dictionary) || !AnimationRequest::ValidIdentifier(clip) || !AnimationRequest::ValidDuration(seconds))
                {
                    Warn("Informe dicionário e animação válidos; duração entre 0 e 600 segundos.");
                    return;
                }
                const auto ped = LocalPedIdentity();
                if (!ped || !IsCurrentPed(*ped)) { Warn("Seu personagem não está disponível."); return; }
                if (!STREAMING::DOES_ANIM_DICT_EXIST(dictionary.c_str())) { Warn("Dicionário de animações não encontrado."); return; }

                AnimationRequest::DictionaryLease lease;
                AnimationRequest::PendingLeaseRegistration pending(g_LxPendingDictionaryLease, lease);
                const auto current = [&] { return g_Running && g_LxAnimationAccepting && generation == g_LxAnimationGeneration && IsCurrentPed(*ped); };
                const auto result = AnimationRequest::WaitForDictionary(
                    [&] { return STREAMING::HAS_ANIM_DICT_LOADED(dictionary.c_str()); },
                    current,
                    [&] {
                        lease.RequestDictionary(
                            [&] { STREAMING::REQUEST_ANIM_DICT(dictionary.c_str()); },
                            [dictionary] {
                                // Normal cleanup and OnDisable run on script
                                // fibers. Never invoke natives from static DLL
                                // destruction after the script runtime stopped.
                                if (g_Running) STREAMING::REMOVE_ANIM_DICT(dictionary.c_str());
                            });
                    },
                    [] { ScriptMgr::Yield(); },
                    [] { return std::chrono::steady_clock::now(); });
                if (result == AnimationRequest::LoadResult::TimedOut) { Warn("A animação não carregou em 5 segundos. Tente outro dicionário."); return; }
                if (result != AnimationRequest::LoadResult::Ready || !current()) return;
                if (ENTITY::GET_ANIM_DURATION(dictionary.c_str(), clip.c_str()) <= 0.0f) { Warn("Animação não encontrada nesse dicionário."); return; }

                // Replacing an animation with another clip from the same owned
                // dictionary transfers its request instead of releasing it while
                // the new playback is borrowing the loaded data.
                if (!lease.OwnsRequest() && g_LxPlayback && g_LxPlayback->dictionary == dictionary)
                    lease = std::move(g_LxPlayback->lease);
                StopOwnedPlayback();
                if (!current()) return;
                TASK::TASK_PLAY_ANIM(ped->handle, dictionary.c_str(), clip.c_str(), 4.0f, -4.0f,
                    AnimationRequest::DurationMilliseconds(seconds), AnimationRequest::Flags(loop, upperBody, movement), 1.0f, false, false, false);
                g_LxPlayback = Playback{*ped, dictionary, clip, {}, std::move(lease)};
            });
        }

        void QueueScenario(std::string scenario, int seconds, bool entryAnimation)
        {
            const auto generation = ++g_LxAnimationGeneration;
            QueueAction([scenario = std::move(scenario), seconds, entryAnimation, generation] {
                if (generation != g_LxAnimationGeneration || !g_Running || !g_LxAnimationAccepting) return;
                if (!AnimationRequest::ValidIdentifier(scenario) || !AnimationRequest::ValidDuration(seconds))
                {
                    Warn("Informe um cenário válido; duração entre 0 e 600 segundos.");
                    return;
                }
                const auto ped = LocalPedIdentity();
                if (!ped || !IsCurrentPed(*ped)) { Warn("Seu personagem não está disponível."); return; }
                if (PED::IS_PED_IN_ANY_VEHICLE(ped->handle, true)) { Warn("Saia do veículo para iniciar um cenário."); return; }
                StopOwnedPlayback();
                if (!IsCurrentPed(*ped)) return;
                auto localPed = Self::GetPed();
                localPed.StartScenario(scenario, AnimationRequest::DurationMilliseconds(seconds), entryAnimation);
                g_LxPlayback = Playback{*ped, {}, {}, scenario, {}};
            });
        }

        void QueueStop()
        {
            const auto generation = ++g_LxAnimationGeneration;
            QueueAction([generation] {
                if (generation == g_LxAnimationGeneration && g_Running) StopOwnedPlayback();
            });
        }
    }

    std::shared_ptr<Category> BuildAnimationsMenu()
    {
        auto menu = std::make_shared<Category>("Animações e cenários");
        menu->AddItem(std::make_shared<ImGuiItem>([] {
            ImGui::PushID("lxAnimations");
            static int animation = 0, scenario = 0, duration = 0;
            static bool loop = true, upperBody = true, movement = true, entry = true;
            static char customDictionary[128]{}, customClip[128]{};
            ImGui::TextWrapped("Animações aplicadas somente ao seu personagem. Parar cancela o carregamento e encerra apenas a reprodução iniciada aqui.");
            ImGui::SetNextItemWidth(150.0f);
            ImGui::InputInt("Duração em segundos##lxDuration", &duration);
            ImGui::TextDisabled("0: até parar ou terminar naturalmente. Máximo: 600 segundos.");
            const bool validDuration = AnimationRequest::ValidDuration(duration);
            if (!validDuration) ImGui::TextWrapped("Use uma duração de 0 a 600 segundos.");

            ImGui::SeparatorText("Emotes");
            if (ImGui::BeginCombo("Animação##lxPreset", animationPresets[animation].label))
            {
                for (int i = 0; i < static_cast<int>(std::size(animationPresets)); ++i)
                    if (ImGui::Selectable(animationPresets[i].label, animation == i)) animation = i;
                ImGui::EndCombo();
            }
            ImGui::Checkbox("Repetir##lxLoop", &loop);
            ImGui::Checkbox("Somente parte superior do corpo##lxUpper", &upperBody);
            ImGui::BeginDisabled(!upperBody);
            ImGui::Checkbox("Permitir movimento##lxMovement", &movement);
            ImGui::EndDisabled();
            ImGui::BeginDisabled(!validDuration);
            if (ImGui::Button("Executar emote##lxPlayPreset"))
                QueueAnimation(animationPresets[animation].dictionary, animationPresets[animation].clip, duration, loop, upperBody, movement);
            ImGui::EndDisabled();

            ImGui::SeparatorText("Animação personalizada");
            ImGui::InputText("Dicionário##lxDictionary", customDictionary, std::size(customDictionary));
            ImGui::InputText("Nome da animação##lxClip", customClip, std::size(customClip));
            ImGui::BeginDisabled(!validDuration || !AnimationRequest::ValidIdentifier(customDictionary) || !AnimationRequest::ValidIdentifier(customClip));
            if (ImGui::Button("Executar animação personalizada##lxCustomPlay"))
                QueueAnimation(customDictionary, customClip, duration, loop, upperBody, movement);
            ImGui::EndDisabled();

            ImGui::SeparatorText("Cenários");
            if (ImGui::BeginCombo("Cenário##lxScenario", scenarioPresets[scenario].label))
            {
                for (int i = 0; i < static_cast<int>(std::size(scenarioPresets)); ++i)
                    if (ImGui::Selectable(scenarioPresets[i].label, scenario == i)) scenario = i;
                ImGui::EndCombo();
            }
            ImGui::Checkbox("Animação de entrada##lxEntry", &entry);
            ImGui::TextDisabled("Cenários usam corpo inteiro e precisam do personagem fora do veículo.");
            ImGui::BeginDisabled(!validDuration);
            if (ImGui::Button("Iniciar cenário##lxStartScenario")) QueueScenario(scenarioPresets[scenario].name, duration, entry);
            ImGui::EndDisabled();
            ImGui::Separator();
            if (ImGui::Button("Parar animação / cenário##lxStop")) QueueStop();
            ImGui::PopID();
        }));
        return menu;
    }
}
