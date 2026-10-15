#include "RandomEvents.hpp"
#include "RandomEventsSafety.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Players.hpp"
#include "game/backend/Self.hpp"
#include "game/backend/Tunables.hpp"
#include "game/backend/ScriptPatches.hpp"
#include "game/gta/data/RandomEvents.hpp"
#include "game/gta/Scripts.hpp"
#include "game/gta/ScriptFunction.hpp"
#include "game/gta/Natives.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/script/globals/GPBD_FM_2.hpp"
#include "types/script/globals/GSBD_RandomEvents.hpp"
#include "types/script/locals/FMRandomEvents.hpp"
#include "types/script/ScriptEvent.hpp"
#include "types/script/GtaThread.hpp"
#include "types/script/CGameScriptHandlerNetComponent.hpp"
#include "types/network/CNetGamePlayer.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <mutex>

namespace YimMenu::Submenus
{
	namespace
	{
		using namespace RandomEventsSafety;
		constexpr int ARMOURED_TRUCK = 16;
		struct ScriptIdentity
		{
			std::uint32_t id = 0;
			std::uintptr_t thread = 0, stack = 0;
			bool operator==(const ScriptIdentity&) const = default;
		};
		ScriptIdentity Identify(rage::scrThread* thread)
		{
			return thread ? ScriptIdentity{thread->m_Context.m_ThreadId, reinterpret_cast<std::uintptr_t>(thread), reinterpret_cast<std::uintptr_t>(thread->m_Stack)} : ScriptIdentity{};
		}
		struct ContextIdentity
		{
			ScriptIdentity freemode;
			PlayerIdentity player;
			std::uintptr_t clients = 0, server = 0, locals = 0;
			bool operator==(const ContextIdentity&) const = default;
		};
		struct Context
		{
			ContextIdentity identity;
			GPBD_FM_2* clients = nullptr;
			GSBD_RandomEvents* server = nullptr;
			RANDOM_EVENTS_FREEMODE_DATA* locals = nullptr;
			std::string error;
			explicit operator bool() const { return error.empty() && locals; }
		};
		Context ReadContext()
		{
			Context context;
			if (!g_Running || !Pointers.IsSessionStarted || !*Pointers.IsSessionStarted)
			{ context.error = "Aguarde uma sessão online do modo livre."; return context; }
			if (NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
			{ context.error = "Aguarde a troca de sessão ou personagem."; return context; }
			const auto slot = Self::GetPlayer().GetId();
			if (slot < 0 || slot >= 32)
			{ context.error = "O jogador local não está disponível."; return context; }
			for (const auto& player : *Players::GetInfoSnapshot())
				if (player.local && player.identity.slot == slot) { context.identity.player = player.identity; break; }
			if (!context.identity.player)
			{ context.error = "O jogador local não está disponível."; return context; }
			context.clients = GPBD_FM_2::Get(); context.server = GSBD_RandomEvents::Get();
			if (!context.clients || !context.server)
			{ context.error = "O bloco de variáveis do modo livre não está carregado."; return context; }
			if (context.server->InitState != eRandomEventInitState::INITIALIZED)
			{ context.error = "Os eventos aleatórios da sessão não foram inicializados."; return context; }
			if (context.clients->Entries[slot].RandomEventsClientData.InitState != eRandomEventClientInitState::INITIALIZED)
			{ context.error = "Os eventos aleatórios não foram inicializados."; return context; }
			const auto freemode = Scripts::FindScriptThread("freemode"_J);
			if (!freemode || freemode->m_Context.m_State == rage::scrThread::State::KILLED || !freemode->m_Context.m_ThreadId)
			{ context.error = "O modo livre não está em execução."; return context; }
			context.locals = RANDOM_EVENTS_FREEMODE_DATA::Get(freemode);
			if (!ContainsLocalRange(reinterpret_cast<std::uintptr_t>(freemode->m_Stack), freemode->m_Context.m_StackSize,
			        reinterpret_cast<std::uintptr_t>(context.locals), sizeof(*context.locals)))
			{ context.locals = nullptr; context.error = "A pilha do modo livre não é válida."; return context; }
			context.identity.freemode = Identify(freemode);
			context.identity.clients = reinterpret_cast<std::uintptr_t>(context.clients);
			context.identity.server = reinterpret_cast<std::uintptr_t>(context.server);
			context.identity.locals = reinterpret_cast<std::uintptr_t>(context.locals);
			return context;
		}
		bool Matches(const Context& context, const ContextIdentity& expected)
		{
			return context && context.identity == expected;
		}
		void Failure(const std::string& message)
		{
			Notifications::Show("Eventos aleatórios", message, NotificationType::Error);
		}
		struct Snapshot
		{
			ContextIdentity context;
			ScriptIdentity eventThread;
			std::array<eRandomEventState, EventCount> states{};
			int event = 0, maxVariation = 0, active = 0, maxActive = 0, subvariation = 0;
			int defaultCooldown = 1800000, defaultAvailability = 900000;
			std::uint64_t selection = 0;
			float range = 0.f;
			bool ready = false, variationsReady = false, hasHostControl = false, localHost = false;
			std::string state, host, error = "Atualizando eventos aleatórios...";
			std::chrono::steady_clock::time_point capturedAt{};
		};
		struct State
		{
			std::mutex mutex;
			Snapshot snapshot;
			bool refreshing = false, fastDesired = false, fastWorker = false;
			int requestedEvent = 0, fastEvent = 0;
			std::uint64_t selection = 1, fastRevision = 0;
			ContextIdentity fastContext;
			std::chrono::steady_clock::time_point nextRefresh{};
			std::array<ScriptPatch, EventCount> patches{};
		};
		State& GetState() { static State state; return state; }
		std::optional<int> QueryVariations(const Context& context, int event)
		{
			if (!ValidEvent(event)) return std::nullopt;
			static ScriptFunction variations("freemode"_J, ScriptPointer("GetNumFMMCVariations", "5D ? ? ? 01 72 02 39 04").Add(1).Rip());
			return LastVariation(variations.Call<int>(context.locals->MissionData.FMMCData[event].FMMCType, 0));
		}
		Snapshot Capture(int event, std::uint64_t selection)
		{
			Snapshot snapshot; snapshot.event = event; snapshot.selection = selection;
			if (!ValidEvent(event)) { snapshot.error = "Seleção de evento inválida."; return snapshot; }
			auto context = ReadContext();
			if (!context) { snapshot.error = context.error; return snapshot; }
			const auto maxVariation = QueryVariations(context, event);
			// A script function can change game state. Reacquire before any later read.
			const auto current = ReadContext();
			if (!Matches(current, context.identity)) { snapshot.error = "O contexto da sessão mudou. Atualize o evento."; return snapshot; }
			context = current; snapshot.context = context.identity;
			snapshot.variationsReady = maxVariation.has_value(); snapshot.maxVariation = maxVariation.value_or(0);
			for (int index = 0; index < EventCount; ++index)
			{
				snapshot.states[index] = context.server->EventData[index].State;
				if (context.clients->Entries[context.identity.player.slot].RandomEventsClientData.EventData[index].State != eRandomEventClientState::INACTIVE) ++snapshot.active;
			}
			static Tunable maxEvents{"FMREMAXACTIVATEDEVENTS"_J};
			snapshot.maxActive = maxEvents.IsReady() ? maxEvents.Get<int>() : 0;
			const auto& data = context.server->EventData[event];
			const auto& local = context.locals->EventData[event];
			snapshot.subvariation = data.Subvariation; snapshot.range = data.TriggerRange;
			snapshot.defaultCooldown = local.InactiveTime; snapshot.defaultAvailability = local.AvailableTime;
			if (event == ARMOURED_TRUCK)
			{
				const auto cooldown = ScriptGlobal(262145).At(33808), availability = ScriptGlobal(262145).At(33809);
				if (cooldown.CanAccess()) snapshot.defaultCooldown = *cooldown.As<int*>();
				if (availability.CanAccess()) snapshot.defaultAvailability = *availability.As<int*>();
			}
			else
			{
				if (auto tune = Tunables::GetTunable(randomEventCooldowns[event])) snapshot.defaultCooldown = *tune->As<int*>();
				if (auto tune = Tunables::GetTunable(randomEventAvailabilities[event])) snapshot.defaultAvailability = *tune->As<int*>();
			}
			const auto remaining = [&](int duration) {
				return Pointers.NetworkTime ? Remaining(duration, *Pointers.NetworkTime, static_cast<std::uint32_t>(data.TimerState.Time), data.TimerState.IsInitialized != 0) : "N/D";
			};
			switch (data.State)
			{
			case eRandomEventState::INACTIVE: snapshot.state = "Inativo — iniciando em " + remaining(local.InactiveTime); break;
			case eRandomEventState::AVAILABLE: snapshot.state = "Disponível — desativando em " + remaining(local.AvailableTime); break;
			case eRandomEventState::ACTIVE: snapshot.state = "Ativo"; break;
			case eRandomEventState::CLEANUP: snapshot.state = "Limpeza"; break;
			default: snapshot.state = "N/D"; break;
			}
			if (data.State == eRandomEventState::ACTIVE)
				if (const auto thread = Scripts::FindScriptThread(randomEventScripts[event]); thread && thread->m_Context.m_State != rage::scrThread::State::KILLED)
					if (const auto net = reinterpret_cast<GtaThread*>(thread)->m_NetComponent)
					{
						snapshot.eventThread = Identify(thread); snapshot.hasHostControl = true; snapshot.localHost = net->IsLocalPlayerHost();
						if (const auto host = net->GetHost()) snapshot.host = host->GetName();
					}
			snapshot.ready = true; snapshot.capturedAt = std::chrono::steady_clock::now(); snapshot.error.clear(); return snapshot;
		}
		void RequestSnapshot(int event, std::uint64_t selection)
		{
			auto& state = GetState();
			{
				std::lock_guard lock(state.mutex);
				if (state.requestedEvent != event || state.selection != selection) state.nextRefresh = {};
				state.requestedEvent = event; state.selection = selection;
				if (state.refreshing || std::chrono::steady_clock::now() < state.nextRefresh) return;
				state.refreshing = true;
			}
			try { FiberPool::Push([] {
				auto& state = GetState();
				int event; std::uint64_t selection;
				{ std::lock_guard lock(state.mutex); event = state.requestedEvent; selection = state.selection; }
				Snapshot snapshot;
				try { snapshot = Capture(event, selection); }
				catch (const std::exception& error) { snapshot.error = error.what(); }
				std::lock_guard lock(state.mutex);
				if (event == state.requestedEvent && selection == state.selection) state.snapshot = std::move(snapshot);
				state.refreshing = false; state.nextRefresh = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
			}); }
			catch (...) { std::lock_guard lock(state.mutex); state.refreshing = false; }
		}
		enum class Action { Start, Stop, Teleport, Host, Cooldown, Availability };
		void Execute(Action action, Snapshot expected, int subvariation = 0, int value = 0, bool minutes = false)
		{
			if (!ValidEvent(expected.event)) { Failure("Seleção de evento inválida."); return; }
			if (!expected.ready || expected.capturedAt > std::chrono::steady_clock::now()
			    || std::chrono::steady_clock::now() - expected.capturedAt > std::chrono::seconds(2))
			{ Failure("As informações do evento expiraram. Atualize o evento."); return; }
			auto context = ReadContext();
			if (!Matches(context, expected.context)) { Failure("O contexto da sessão mudou. Atualize o evento."); return; }
			const auto event = expected.event;
			if (action == Action::Start)
			{
				const auto max = QueryVariations(context, event);
				context = ReadContext();
				if (!Matches(context, expected.context)) { Failure("O contexto da sessão mudou. Atualize o evento."); return; }
				if (!max || subvariation < 0 || subvariation > *max) { Failure("O local selecionado não está disponível para este evento."); return; }
				if (context.server->EventData[event].State == eRandomEventState::ACTIVE) { Failure("O evento já está ativo."); return; }
				SCRIPT_EVENT_REQUEST_RANDOM_EVENT request;
				request.FMMCType = context.locals->MissionData.FMMCData[event].FMMCType; request.Subvariation = subvariation; request.PlayersToSend = 1;
				request.Send(); ScriptMgr::Yield(100ms);
				context = ReadContext(); // Never reuse pointers acquired before Yield.
				if (Matches(context, expected.context) && context.server->EventData[event].State == eRandomEventState::INACTIVE)
					Failure("Não foi possível iniciar o evento. Você é anfitrião do modo livre?");
				return;
			}
			if (action == Action::Cooldown || action == Action::Availability)
			{
				const auto ms = Milliseconds(value, minutes);
				if (!ms) { Failure("Use um tempo entre 0 e 2147483647 ms, ou entre 0 e 35791 minutos."); return; }
				if (action == Action::Cooldown) context.locals->EventData[event].InactiveTime = *ms;
				else context.locals->EventData[event].AvailableTime = *ms;
				return;
			}
			const auto state = context.server->EventData[event].State;
			if (action == Action::Teleport)
			{
				if (state != eRandomEventState::AVAILABLE && state != eRandomEventState::ACTIVE) { Failure("O evento não está ativo."); return; }
				const auto position = context.server->EventData[event].TriggerPosition;
				if ((position.x != 0.f || position.y != 0.f || position.z != 0.f)
				    && std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z))
				{ if (auto ped = Self::GetPed()) ped.TeleportTo(rage::fvector3{position.x, position.y, position.z}); }
				else Failure("Não foi possível ir ao evento. As coordenadas não são válidas.");
				return;
			}
			if (action == Action::Stop && state == eRandomEventState::AVAILABLE)
			{ context.server->EventData[event].State = eRandomEventState::CLEANUP; return; }
			if (state != eRandomEventState::ACTIVE) { Failure("O evento não está ativo."); return; }
			const auto thread = Scripts::FindScriptThread(randomEventScripts[event]);
			if (!thread || !expected.eventThread.id || Identify(thread) != expected.eventThread || thread->m_Context.m_State == rage::scrThread::State::KILLED)
			{ Failure("O script do evento mudou ou não está ativo. Atualize o evento."); return; }
			const auto net = reinterpret_cast<GtaThread*>(thread)->m_NetComponent;
			if (!net) return;
			if (action == Action::Host) { Scripts::ForceScriptHost(thread); return; }
			if (net->IsLocalPlayerHost())
			{
				ScriptFunction stop(randomEventScripts[event], ScriptPointer("SetFMContentScriptServerState", "5D ? ? ? 55 2E 00 5D").Add(1).Rip()); stop.Call<void>(3);
			}
			else
			{
				ScriptFunction stop(randomEventScripts[event], ScriptPointer("SetFMContentScriptClientState", "5D ? ? ? 55 08 00 74").Add(1).Rip()); stop.Call<void>(3);
			}
		}
		void DisableFastPatches()
		{
			for (auto& patch : GetState().patches) if (patch) patch->Disable();
		}
		void RunFastCoordinates()
		{
			auto& state = GetState();
			try
			{
				for (;;)
				{
					bool desired; int event; std::uint64_t revision; ContextIdentity expected;
					{ std::lock_guard lock(state.mutex); desired = state.fastDesired && g_Running; event = state.fastEvent; expected = state.fastContext; revision = state.fastRevision; }
					if (!desired)
					{
						DisableFastPatches();
						std::lock_guard lock(state.mutex);
						if (state.fastDesired && g_Running) continue;
						state.fastDesired = false; state.fastWorker = false; return;
					}
					if (!ValidEvent(event) || !Matches(ReadContext(), expected))
					{
						std::lock_guard lock(state.mutex);
						if (state.fastRevision == revision) state.fastDesired = false;
						continue;
					}
					for (int index = 0; index < EventCount; ++index) if (index != event && state.patches[index]) state.patches[index]->Disable();
					if (!state.patches[event]) state.patches[event] = ScriptPatches::AddPatch(randomEventScripts[event], ScriptPointer("SendUpdateRECoordsTSECooldownPatch", "43 88 13 2E 00 01"), {0x71, 0x00, 0x00});
					state.patches[event]->Enable();
					ScriptMgr::Yield(250ms);
				}
			}
			catch (...) { DisableFastPatches(); std::lock_guard lock(state.mutex); state.fastDesired = false; state.fastWorker = false; }
		}
		void RequestFastCoordinates(bool enabled, int event, const ContextIdentity& context)
		{
			auto& state = GetState(); bool enqueue = false;
			{ std::lock_guard lock(state.mutex); state.fastDesired = enabled && g_Running; state.fastEvent = event; state.fastContext = context; ++state.fastRevision;
				if (state.fastDesired && !state.fastWorker) { state.fastWorker = true; enqueue = true; } }
			if (enqueue)
				try { FiberPool::Push(RunFastCoordinates); }
				catch (...) { std::lock_guard lock(state.mutex); state.fastDesired = false; state.fastWorker = false; }
		}
	}

	std::shared_ptr<Category> BuildRandomEventsMenu()
	{
		auto menu = std::make_shared<Category>("Random Events");
		menu->AddItem(std::make_unique<ImGuiItem>([] {
			static int selectedEvent = 0, selectedSubvariation = 0, cooldown = 1800000, availability = 900000;
			static bool minutes = false;
			static std::uint64_t selection = 1, defaultsSelection = 0;
			static ContextIdentity defaultsContext;
			RequestSnapshot(selectedEvent, selection);
			Snapshot snapshot; bool fast;
			{ std::lock_guard lock(GetState().mutex); snapshot = GetState().snapshot; fast = GetState().fastDesired; }
			if (!snapshot.ready) { ImGui::TextWrapped("%s", snapshot.error.c_str()); return; }
			if (snapshot.event == selectedEvent && snapshot.selection == selection && (defaultsSelection != selection || defaultsContext != snapshot.context))
			{ cooldown = snapshot.defaultCooldown; availability = snapshot.defaultAvailability; selectedSubvariation = 0; defaultsSelection = selection; defaultsContext = snapshot.context; }
			if (ImGui::BeginCombo("Selecionar evento", randomEventNames[selectedEvent]))
			{
				for (int event = 0; event < EventCount; ++event)
				{
					const auto state = snapshot.states[event];
					const auto color = state == eRandomEventState::ACTIVE ? ImVec4(0,1,0,1) : state == eRandomEventState::AVAILABLE ? ImVec4(1,1,1,1) : ImVec4(1,0,0,1);
					ImGui::PushStyleColor(ImGuiCol_Text, color);
					if (ImGui::Selectable(randomEventNames[event], event == selectedEvent))
					{ selectedEvent = event; selectedSubvariation = 0; ++selection; RequestSnapshot(event, selection); if (fast) RequestFastCoordinates(true, event, snapshot.context); }
					ImGui::PopStyleColor();
				}
				ImGui::EndCombo();
			}
			const bool ready = snapshot.event == selectedEvent && snapshot.selection == selection;
			const auto maximum = ready ? snapshot.maxVariation : 0;
			if (ImGui::InputInt(std::format("Selecionar local (0–{})", maximum).c_str(), &selectedSubvariation)) selectedSubvariation = std::clamp(selectedSubvariation, 0, maximum);
			if (snapshot.active >= snapshot.maxActive) ImGui::TextColored(ImVec4(1,0,0,1), "Eventos ativos: %d/%d", snapshot.active, snapshot.maxActive);
			else ImGui::Text("Eventos ativos: %d/%d", snapshot.active, snapshot.maxActive);
			ImGui::BeginDisabled(!ready);
			const auto queue = [&](Action action, int value = 0) {
				FiberPool::Push([action, snapshot, location = selectedSubvariation, value, inMinutes = minutes] { Execute(action, snapshot, location, value, inMinutes); });
			};
			ImGui::BeginDisabled(!snapshot.variationsReady);
			if (ImGui::Button("Iniciar evento")) queue(Action::Start);
			ImGui::EndDisabled();
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Exige ser anfitrião do script do modo livre.");
			ImGui::SameLine(); if (ImGui::Button("Encerrar evento")) queue(Action::Stop);
			ImGui::SameLine(); if (ImGui::Button("Ir ao evento")) queue(Action::Teleport);
			if (snapshot.hasHostControl && snapshot.states[selectedEvent] == eRandomEventState::ACTIVE)
			{
				if (!snapshot.host.empty()) ImGui::Text("Anfitrião: %s", snapshot.host.c_str());
				ImGui::SameLine(); ImGui::BeginDisabled(snapshot.localHost);
				if (ImGui::SmallButton("Assumir controle")) queue(Action::Host);
				ImGui::EndDisabled();
			}
			ImGui::Text("Estado: %s", snapshot.state.c_str());
			if (snapshot.states[selectedEvent] == eRandomEventState::INACTIVE) { ImGui::Text("Local: N/D"); ImGui::Text("Raio de ativação: N/D"); }
			else { ImGui::Text("Local: %d", snapshot.subvariation); ImGui::Text("Raio de ativação: %.2f", snapshot.range); }
			ImGui::SeparatorText("Espera e disponibilidade");
			ImGui::InputInt("##cooldown", &cooldown); ImGui::SameLine(); if (ImGui::Button("Definir tempo de espera")) queue(Action::Cooldown, cooldown);
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Exige ser anfitrião do script do modo livre.");
			ImGui::InputInt("##availability", &availability); ImGui::SameLine(); if (ImGui::Button("Definir disponibilidade")) queue(Action::Availability, availability);
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Exige ser anfitrião do script do modo livre.");
			ImGui::Checkbox("Aplicar em minutos", &minutes);
			ImGui::TextWrapped("Valores: 0–2147483647 ms ou 0–35791 minutos.");
			if (ImGui::Checkbox("Atualização rápida de coordenadas", &fast)) RequestFastCoordinates(fast, selectedEvent, snapshot.context);
			ImGui::TextWrapped("Experimental: reduz a espera das coordenadas somente no evento selecionado. Desligado usa a espera original do jogo. O ajuste é restaurado ao desligar ou sair deste contexto de sessão.");
			ImGui::EndDisabled();
		}));
		return menu;
	}
}
