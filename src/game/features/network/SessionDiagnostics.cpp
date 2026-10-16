#include "core/commands/LoopedCommand.hpp"
#include "core/commands/Commands.hpp"
#include "game/backend/SessionTrace.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "types/network/rlGamerInfo.hpp"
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
		sample.signedIn = NETWORK::NETWORK_IS_SIGNED_IN();
		sample.signedOnline = NETWORK::NETWORK_IS_SIGNED_ONLINE();
		sample.cloudAvailable = NETWORK::NETWORK_IS_CLOUD_AVAILABLE();
		sample.credentialsValid = NETWORK::NETWORK_HAS_VALID_ROS_CREDENTIALS();
		sample.strictNatWarning = NETWORK::NETWORK_SHOULD_SHOW_STRICT_NAT_WARNING();
		sample.connection = g_ConnectionDiagnostics.Read();
		if (sample.active && sample.started)
		{
			sample.hosting = NETWORK::NETWORK_IS_HOST();
			sample.players = NETWORK::NETWORK_GET_NUM_CONNECTED_PLAYERS();
			sample.hostIndex = NETWORK::NETWORK_GET_HOST_PLAYER_INDEX();
			const int localId = PLAYER::PLAYER_ID();
			if (sample.hostIndex >= 0 && sample.hostIndex < 32 && sample.hostIndex != localId
			    && NETWORK::NETWORK_IS_PLAYER_CONNECTED(sample.hostIndex))
				sample.hostRelay = NETWORK::NETWORK_IS_CONNECTED_VIA_RELAY(sample.hostIndex) ? 1 : 0;
			auto player = Self::GetPlayer();
			if (player.IsValid())
			{
				if (const auto* info = player.GetGamerInfo())
				{
					sample.localNatAvailable = true;
					sample.localNatRaw = info->m_NatType;
					sample.forceRelays = info->m_ForceRelays;
				}
			}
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
			LOGF(INFO, "[lxmenu network] schema=2 signed_in={} signed_online={} cloud_available={} credentials_valid={} strict_nat_warning={} local_nat_available={} local_nat_raw={} force_relays={} host_relay={} transport_error_2={} transport_closed_3={} bandwidth_exceeded_6={} out_of_memory_7={} kick_messages={} detail_reason=not_exposed",
			    s.signedIn, s.signedOnline, s.cloudAvailable, s.credentialsValid, s.strictNatWarning,
			    s.localNatAvailable, s.localNatRaw, s.forceRelays, s.hostRelay, s.connection.errors,
			    s.connection.closed, s.connection.bandwidth, s.connection.outOfMemory, s.connection.kickMessages);
			if (event->peerLoss || event->sessionEnded)
				LOGF(INFO, "[lxmenu disconnect] observation={} previous_players={} current_players={} previous_observed_session_ms={} trace_ms={} reason=not_reported transport_counts_are_observations_not_cause=true",
				    event->peerLoss ? "peer_loss" : "session_ended", event->previousPlayers, s.players,
				    event->previousObservedSessionMs, event->sinceTraceMs);
		}
	public:
		SessionDiagnostics(std::string name, std::string label, std::string description) : LoopedCommand(name, label, description)
		{
			m_State = true;
		}
	};
	static SessionDiagnostics _SessionDiagnostics{"lxsessiondiagnostics", "Registrar diagnóstico de sessão",
	    "Registra sessão, eventos de conexão, aviso de NAT e relay no log. Códigos observados não comprovam a causa da queda. Não registra nomes, IDs ou IPs; não altera a conexão."};
}
