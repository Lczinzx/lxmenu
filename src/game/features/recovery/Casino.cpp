#include "core/commands/LoopedCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/ScriptLocal.hpp"
#include "game/gta/Stats.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/backend/Tunables.hpp"
#include "core/backend/ScriptMgr.hpp"

#include <set>
#include <chrono>


namespace YimMenu::Features
{
	class CasinoManipulateRigSlotMachines : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		int slots_random_results_table = 1357; // Static_1381.f_1[][]
		std::set<int> slots_blacklist = {9, 21, 22, 87, 152};
		int spin_state_var = 1675;
		std::set<int> spin_state_whitelist = {8, 14};

		struct SlotsContext
		{
			rage::scrThread* thread;
			void* stack;
			std::uint32_t id;
		};

		rage::scrThread* CurrentThread()
		{
			if (!g_Running || !Scripts::SafeToModifyFreemodeBroadcastGlobals()
			    || !SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("casino_slots"_J))
				return nullptr;
			auto thread = Scripts::FindScriptThread("casino_slots"_J);
			if (!thread || !thread->m_Stack || !thread->m_Context.m_ThreadId
			    || thread->m_Context.m_State == rage::scrThread::State::KILLED)
				return nullptr;
			return thread;
		}

		bool StillCurrent(const SlotsContext& context)
		{
			// Resolve again before dereferencing the old thread: it may have been
			// unloaded or its address reused while this command yielded.
			auto current = CurrentThread();
			return current && current == context.thread && current->m_Stack == context.stack
			    && current->m_Context.m_ThreadId == context.id;
		}

		bool PrepareHost(const SlotsContext& context)
		{
			Player host = NETWORK::NETWORK_GET_HOST_OF_SCRIPT("casino_slots", -1, 0);
			if (host.GetId() != Self::GetPlayer().GetId())
				Scripts::ForceScriptHost(context.thread);
			return StillCurrent(context);
		}

		virtual void OnTick() override
		{
			if (auto thread = CurrentThread())
			{
				const SlotsContext context{thread, thread->m_Stack, thread->m_Context.m_ThreadId};
				if (!PrepareHost(context)) return;
				int* spin_state = ScriptLocal(thread, spin_state_var).As<int*>();


				bool needs_run = false;
				for (int slots_iter = 3; slots_iter <= 196; ++slots_iter)
				{
					if (!slots_blacklist.contains(slots_iter))
					{
						if (*ScriptLocal(thread, slots_random_results_table + slots_iter).As<int*>() != 6)
						{
							needs_run = true;
							break;
						}
					}
				}
				if (needs_run)
				{
					for (int slots_iter = 3; slots_iter <= 196; ++slots_iter)
					{
						if (!slots_blacklist.contains(slots_iter) && spin_state_whitelist.contains(*spin_state))
						{
							int slot_result = 6;
							*ScriptLocal(thread, slots_random_results_table + slots_iter).As<int*>() = slot_result;
						}
					}
				}
			}
		}

		virtual void OnDisable() override
		{
			if (auto thread = CurrentThread())
			{
				const SlotsContext context{thread, thread->m_Stack, thread->m_Context.m_ThreadId};
				if (!PrepareHost(context)) return;
				int* spin_state = ScriptLocal(thread, spin_state_var).As<int*>();
				const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
				unsigned waits = 0;
				// Cleanup cannot retain an unloaded script or occupy a worker forever.
				while (!spin_state_whitelist.contains(*spin_state))
				{
					if (waits++ >= 300 || std::chrono::steady_clock::now() >= deadline) return;
					ScriptMgr::Yield();
					if (!StillCurrent(context)) return;
					spin_state = ScriptLocal(thread, spin_state_var).As<int*>();
				}

				for (int slots_iter = 3; slots_iter <= 196; ++slots_iter)
				{
					if (!slots_blacklist.contains(slots_iter))
					{
						int slot_result = 6;
						std::srand(static_cast<unsigned int>(std::time(0)) + slots_iter);
						slot_result = 3 + std ::rand() % 7; // Generates a pseudo random number [3,9] 
						*ScriptLocal(thread, slots_random_results_table + slots_iter).As<int*>() = slot_result;
					}
				}
			}
		}
	};

	static CasinoManipulateRigSlotMachines _CasinoManipulateRigSlotMachines{"casinomanipulaterigslotmachines", "Caça-níqueis experimental", "Altera os resultados locais do minijogo. Não confirma crédito nem salvamento na conta; uma transação recusada por inventário ou preço continua sendo uma falha."};
}
