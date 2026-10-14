#include "core/commands/LoopedCommand.hpp"
#include "core/commands/Commands.hpp"
#include "game/backend/SessionTrace.hpp"
#include "game/gta/Natives.hpp"
#include <chrono>

namespace YimMenu::Features
{
	static SessionSnapshot ReadSessionSnapshot()
	{
		SessionSnapshot sample;
		sample.active = NETWORK::NETWORK_IS_SESSION_ACTIVE();
		sample.started = NETWORK::NETWORK_IS_SESSION_STARTED();
		sample.transition = NETWORK::NETWORK_IS_IN_TRANSITION();
		sample.overlay = HUD::IS_SOCIAL_CLUB_ACTIVE();
		if (sample.active && sample.started)
		{
			sample.hosting = NETWORK::NETWORK_IS_HOST();
			sample.players = NETWORK::NETWORK_GET_NUM_CONNECTED_PLAYERS();
			sample.hostIndex = NETWORK::NETWORK_GET_HOST_PLAYER_INDEX();
		}
		auto pool = Commands::GetCommand<BoolCommand>("cheaterpool"_J);
		auto fast = Commands::GetCommand<BoolCommand>("fastjoin"_J);
		sample.compatiblePool = pool && pool->GetState();
		sample.fastJoin = fast && fast->GetState();
		sample.poolReady = pool && pool->IsReady();
		sample.fastJoinReady = fast && fast->IsReady();
		return sample;
	}

	class SessionDiagnostics : public LoopedCommand
	{
		SessionTrace m_Trace;
		std::chrono::steady_clock::time_point m_NextSample{};
		void OnEnable() override
		{
			m_Trace = {};
			m_NextSample = {};
		}
		void OnTick() override
		{
			const auto now = std::chrono::steady_clock::now();
			if (now < m_NextSample) return;
			m_NextSample = now + std::chrono::seconds(1);
			const auto event = m_Trace.Observe(ReadSessionSnapshot(),
			    std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
			if (!event) return;
			const auto& s = event->snapshot;
			LOGF(INFO, "[lxmenu session] trace_ms={} observed_session_ms={} changed={} active={} started={} transition={} social_club={} hosting={} players={} host_index={} compatible_pool={} fast_join={} pool_ready={} fast_join_ready={}",
			    event->sinceTraceMs, event->observedSessionMs, event->changed, s.active, s.started, s.transition,
			    s.overlay, s.hosting, s.players, s.hostIndex, s.compatiblePool, s.fastJoin, s.poolReady, s.fastJoinReady);
		}
	public:
		SessionDiagnostics(std::string name, std::string label, std::string description) : LoopedCommand(name, label, description)
		{
			m_State = true;
		}
	};
	static SessionDiagnostics _SessionDiagnostics{"lxsessiondiagnostics", "Registrar diagnóstico de sessão",
	    "Registra estados, transições, quantidade de jogadores e índice do anfitrião no log. Não registra nomes, IDs Rockstar ou endereços de rede. Não altera a conexão nem identifica sozinho a causa de uma queda."};
}
