#include "LocalTeleport.hpp"
#include "Self.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::LocalTeleport
{
    namespace
    {
        TeleportHistory::History history;
        std::uint64_t epoch = 0;
        bool online = false, changing = false;

        void ObserveContext()
        {
            if (!g_Running) { history.Clear(); return; }
            const bool active = NETWORK::NETWORK_IS_SESSION_ACTIVE() && NETWORK::NETWORK_IS_SESSION_STARTED();
            const bool transition = NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS();
            if (online != active || (transition && !changing)) { ++epoch; history.Clear(); }
            online = active;
            changing = transition;
            auto ped = Self::GetPed();
            if (!ped || ped.GetHandle() != PLAYER::PLAYER_PED_ID() || ENTITY::IS_ENTITY_DEAD(ped.GetHandle(), false))
            {
                history.Clear();
                return;
            }
            if (history.HasState())
            {
                Entity entity = ped;
                if (auto vehicle = ped.GetVehicle()) entity = vehicle;
                history.Match({ped.GetHandle(),entity.GetHandle(),ped.GetModel(),entity.GetModel(),epoch});
            }
        }

        struct LocalState { Ped ped; Entity entity; TeleportHistory::Context context; };
        std::optional<LocalState> Current()
        {
            if (!g_Running) return std::nullopt;
            ObserveContext();
            auto ped = Self::GetPed();
            if (changing || !ped || ped.GetHandle() != PLAYER::PLAYER_PED_ID() || ENTITY::IS_ENTITY_DEAD(ped.GetHandle(), false)) return std::nullopt;
            Entity entity = ped;
            if (auto vehicle = ped.GetVehicle()) entity = vehicle;
            if (!entity.HasControl()) return std::nullopt;
            return LocalState{ped, entity, {ped.GetHandle(),entity.GetHandle(),ped.GetModel(),entity.GetModel(),epoch}};
        }
        TeleportHistory::Point Position(Entity entity)
        {
            auto pos = entity.GetPosition();
            return {pos.x,pos.y,pos.z,entity.GetHeading()};
        }

        class Lifecycle : public LoopedCommand
        {
            void OnCall() override {}
            void OnTick() override { ObserveContext(); }
        public:
            Lifecycle() : LoopedCommand("lxtphistoryservice", "Histórico local de teletransporte", "Serviço interno de invalidação do histórico") { m_State = true; }
            bool ShouldSaveState() const override { return false; }
        } lifecycle;
    }

    std::optional<TeleportHistory::Entry> Capture(Ped& ped, const rage::fvector3& destination) noexcept
    {
        try
        {
            if (!g_Running) return std::nullopt;
            // Do not add reads or state to teleports of remote players.
            if (ped.GetHandle() != PLAYER::PLAYER_PED_ID()) return std::nullopt;
            auto current = Current();
            if (!current || current->context.ped != ped.GetHandle()) return std::nullopt;
            const auto origin = Position(current->entity);
            const TeleportHistory::Point target{destination.x,destination.y,destination.z,origin.heading};
            if (!origin.Valid() || !target.Valid()) return std::nullopt;
            return TeleportHistory::Entry{current->context,origin,target};
        }
        catch (...) { return std::nullopt; } // History must never change the original teleport's outcome.
    }
    void Commit(const std::optional<TeleportHistory::Entry>& entry) noexcept
    {
        if (!entry) return;
        try
        {
            auto current = Current();
            if (!current || current->context != entry->context) return;
            const auto observed = Position(current->entity);
            if (!TeleportHistory::Near(entry->destination, observed)) return;
            auto recorded = *entry;
            recorded.destination = observed;
            history.Record(recorded);
        }
        catch (...) {}
    }
    bool Undo()
    {
        auto current = Current();
        if (!current) return false;
        const auto target = history.UndoTarget(current->context);
        if (!target) return false;
        STREAMING::REQUEST_COLLISION_AT_COORD(target->x,target->y,target->z);
        current->entity.SetPosition({target->x,target->y,target->z});
        current->entity.SetHeading(target->heading);
        return history.ConfirmUndo(current->context, Position(current->entity));
    }
    bool Repeat()
    {
        auto current = Current();
        if (!current) return false;
        const auto target = history.RepeatTarget(current->context);
        if (!target) return false;
        STREAMING::REQUEST_COLLISION_AT_COORD(target->x,target->y,target->z);
        current->ped.TeleportTo({target->x,target->y,target->z});
        return TeleportHistory::Near(*target, Position(current->entity));
    }
    void Clear() { history.Clear(); }
}
