#include "core/hooking/DetourHook.hpp"
#include "core/scripting/LuaManager.hpp"
#include "game/backend/AnticheatBypass.hpp"
#include "game/backend/Players.hpp"
#include "game/frontend/ChatDisplay.hpp"
#include "game/hooks/Hooks.hpp"
#include "game/gta/Packet.hpp"
#include "game/backend/Self.hpp"
#include "game/backend/ReliablePacketReader.hpp"
#include "game/backend/PackedEventReader.hpp"
#include "game/backend/ControlPayloadReader.hpp"
#include "game/backend/ConnectionDiagnostics.hpp"
#include "types/network/netEvent.hpp"
#include "types/network/netMessage.hpp"
#include "types/rage/datBitBuffer.hpp"
#include "core/frontend/widgets/imgui_colors.h"

namespace YimMenu::Hooks
{
	static std::optional<rage::netMessage::Type> ReadType(rage::datBitBuffer& buffer)
	{
		if (!HasPacketBits(buffer, 15)) return std::nullopt;
		if (buffer.Read<int>(14) != 0x3246)
			return std::nullopt;

		auto extended = buffer.Read<bool>(1);
		if (!HasPacketBits(buffer, extended ? 16 : 8)) return std::nullopt;
		return buffer.Read<rage::netMessage::Type>(extended ? 16 : 8);
	}

	void Network::ReceiveNetMessage(void* a1, rage::netConnectionManager* mgr, rage::netEvent* event)
	{
		if (!g_Running)
			return BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);

		const auto transportType = event->GetEventType();
		if (transportType != rage::netEvent::Type::FrameReceived)
		{
			g_ConnectionDiagnostics.ObserveTransport(static_cast<int>(transportType));
			return BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);
		}

		// TODO: port security ID stuff from V1
		auto fr_evt = reinterpret_cast<rage::netEventFrameReceived*>(event);
		if (!fr_evt->m_Data || fr_evt->m_Length > UINT32_MAX / 8)
			return BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);
		rage::datBitBuffer buffer(fr_evt->m_Data, fr_evt->m_Length, true);

		rage::netMessage::Type type = ReadType(buffer).value_or(rage::netMessage::Type::Invalid);

		switch (type)
		{
		case rage::netMessage::Type::TextMessage:
		{
			auto player = Players::GetByMessageId(fr_evt->m_MsgId);
			if (player)
			{
				char msg[256]{};
				buffer.ReadString(msg, sizeof(msg)); // we don't need the rest

				if (!LuaManager::DispatchEvent(MenuEvent::ChatMessageReceived, [player, msg](lua_State* state){
					lua_pushinteger(state, player.GetId());
					lua_pushstring(state, msg);
					return 2;
				}))
					return;

				ChatDisplay::Show(player.GetName(), msg, ImGui::Colors::LightBlue);
			}
			return; // the game doesn't handle that anyway
		}
		case rage::netMessage::Type::PackedEvents:
		{
			auto player = Players::GetByMessageId(fr_evt->m_MsgId);

			if (!player)
				break;

			auto records = ReadPackedEvents(buffer);
			if (!records) break; // Incomplete frames go unchanged to the original receiver.
			for (auto& record : *records)
			{
				rage::datBitBuffer event_buffer(record.payload.data(), static_cast<unsigned>(record.payload.size()), true);
				event_buffer.m_MaxBit = record.payloadBits;
				ReceiveNetGameEvent(player, record.eventId, record.eventIndex, record.handledBits, event_buffer);
			}

			break;
		}
		case rage::netMessage::Type::PackedReliables:
		{
			auto player = Players::GetByMessageId(fr_evt->m_MsgId);
			auto records = ReadReliableDeletions(buffer);
			if (!records) break; // Leave incomplete frames to the original receiver.
			for (const auto& record : *records)
			{
				auto id = record.objectId;
				bool reject = false;

				if (Self::GetPed().GetPointer<void*>() && Self::GetPed().GetNetworkObjectId() == id)
				{
					if (player)
						LOGF(WARNING, "Blocked player deletion crash from {}", player.GetName());
					reject = true;
				}

				if (Self::GetVehicle() && Self::GetVehicle().HasControl() && Self::GetVehicle().GetNetworkObjectId() == id)
				{
					if (player)
						LOGF(WARNING, "Blocked vehicle deletion from {}", player.GetName());
					reject = true;
				}

				if (reject)
				{
					rage::datBitBuffer write_buf(fr_evt->m_Data, fr_evt->m_Length);
					write_buf.Seek(record.bitOffset);
					write_buf.Write<std::uint16_t>(0xFFFF, 16);
				}
			}

			break;
		}
		case rage::netMessage::Type::KickPlayer:
		{
			g_ConnectionDiagnostics.ObserveKickMessage();
			if (!AnticheatBypass::IsFSLProvidingBattlEyeBypass())
				return;
			break;
		}
		case rage::netMessage::Type::BattlEyeCmd:
		{
			if (!AnticheatBypass::IsFSLProvidingBattlEyeBypass() && !AnticheatBypass::IsBattlEyeRunning())
			{
				const auto payload = ReadControlPayload(buffer);
				// Leave unsupported/truncated input and the client direction to
				// the original receiver, with the game frame untouched.
				if (!payload || payload->fromClient)
					break;
				const auto& data = payload->data;
				const auto size = payload->length;

				Packet reply;
				char reply_buf[1028]{};
				int reply_sz = 0;

				auto op = data[0];

				if (op == 0)
				{
					char payload[] = {0x0, 0x5};
					reply_sz = sizeof(payload);
					memcpy(reply_buf, payload, reply_sz);
				}
				else if (op == 2 || op == 4)
				{
					char payload[] = {op, data[1]};
					reply_sz = sizeof(payload);
					memcpy(reply_buf, payload, reply_sz);
				}
				else if (op == 9)
				{
					reply_sz = size;
					memcpy(reply_buf, data.data(), reply_sz);
				}

				reply.WriteMessageHeader(rage::netMessage::Type::BattlEyeCmd);
				reply.GetBuffer().Write<int>(reply_sz, 11);
				reply.GetBuffer().Write<bool>(true, 1);
				reply.GetBuffer().Seek(4);
				reply.GetBuffer().WriteArrayBytes(reply_buf, reply_sz);
				reply.Send(fr_evt->m_MsgId);
				return;
			}
			break;
		}
		default:
			break;
		}

		BaseHook::Get<Network::ReceiveNetMessage, DetourHook<decltype(&Network::ReceiveNetMessage)>>()->Original()(a1, mgr, event);
	}
}
