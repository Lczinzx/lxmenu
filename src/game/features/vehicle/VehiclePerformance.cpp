#include "core/commands/BoolCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "game/backend/VehiclePerformancePlan.hpp"
#include "game/gta/Natives.hpp"
#include "types/pad/ControllerInputs.hpp"

namespace YimMenu::Features
{
    static IntCommand _LXVehicleTorquePercent{"lxvehicletorquepercent", "Torque do motor (%)",
        "20% a 180% do torque normal; 100% deixa o comportamento normal do jogo. Não altera a tabela de handling.", 20, 180, 100};
    static BoolCommand _LXVehicleTorqueAcceleratorOnly{"lxvehicletorqueacceleratoronly", "Somente enquanto acelera",
        "Aplica o torque escolhido enquanto o acelerador está pressionado. Só funciona junto ao ajuste de torque.", true};
    namespace
    {
        namespace Performance = VehiclePerformancePlan;
        bool HasControl(int entity)
        {
            return !NETWORK::NETWORK_GET_ENTITY_IS_NETWORKED(entity) || NETWORK::NETWORK_HAS_CONTROL_OF_ENTITY(entity);
        }
        Performance::Context ReadContext()
        {
            Performance::Context context;
            if (!g_Running) return context;
            context.transitioning = NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS();
            if (context.transitioning) return context;
            const int ped = PLAYER::PLAYER_PED_ID();
            if (!ped || !ENTITY::DOES_ENTITY_EXIST(ped) || !ENTITY::IS_ENTITY_A_PED(ped)
                || ENTITY::IS_ENTITY_DEAD(ped, false) || PED::IS_PED_DEAD_OR_DYING(ped, true)
                || !PED::IS_PED_SITTING_IN_ANY_VEHICLE(ped) || PED::IS_PED_GETTING_INTO_A_VEHICLE(ped)
                || PED::IS_PED_JUMPING_OUT_OF_VEHICLE(ped)) return context;
            const int vehicle = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            if (!vehicle || !ENTITY::DOES_ENTITY_EXIST(vehicle) || !ENTITY::IS_ENTITY_A_VEHICLE(vehicle)
                || ENTITY::IS_ENTITY_DEAD(vehicle, false) || !PED::IS_PED_SITTING_IN_VEHICLE(ped, vehicle)) return context;
            const auto pedModel = ENTITY::GET_ENTITY_MODEL(ped), vehicleModel = ENTITY::GET_ENTITY_MODEL(vehicle);
            if (!pedModel || !vehicleModel || !STREAMING::IS_MODEL_A_PED(pedModel) || !STREAMING::IS_MODEL_A_VEHICLE(vehicleModel)) return context;
            context.identity = {ped, vehicle, pedModel, vehicleModel};
            context.available = context.pedAlive = context.vehicleAlive = true;
            context.pedControl = HasControl(ped);
            context.vehicleControl = HasControl(vehicle);
            context.driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle, -1, false) == ped;
            context.supportedRoadModel = VEHICLE::IS_THIS_MODEL_A_CAR(vehicleModel)
                || VEHICLE::IS_THIS_MODEL_A_BIKE(vehicleModel) || VEHICLE::IS_THIS_MODEL_A_QUADBIKE(vehicleModel);
            context.engineRunning = VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(vehicle);
            context.accelerating = PAD::IS_CONTROL_PRESSED(0, static_cast<int>(ControllerInputs::INPUT_VEH_ACCELERATE));
            return context;
        }
        class VehicleTorque : public LoopedCommand
        {
            using LoopedCommand::LoopedCommand;
            void OnTick() override
            {
                if (!g_Running || !GetState() || !IsReady()) return;
                const int percent = _LXVehicleTorquePercent.GetState();
                const bool acceleratorOnly = _LXVehicleTorqueAcceleratorOnly.GetState();
                if (percent == 100) return;
                const auto current = ReadContext();
                const auto request = Performance::Plan(true, percent, acceleratorOnly, current);
                if (!request) return;
                const auto fresh = ReadContext();
                if (!g_Running || !GetState() || !IsReady() || !Performance::MayApply(*request, fresh)) return;
                // GTA's original native requires a call every frame. Stopping
                // calls removes this effect without touching persistent speed,
                // transmission or handling values, including an old vehicle.
                VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(request->target.vehicle, request->Multiplier());
            }
        };
    }
    static VehicleTorque _LXVehicleTorque{"lxvehicletorque", "Ajuste de torque por quadro",
        "Ajusta o torque do veículo terrestre atual enquanto você dirige e tem controle local. Desativar encerra o efeito por quadro; nenhum limite de velocidade é gravado."};
}
