#include "core/commands/BoolCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "game/backend/SurvivalPlan.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
    namespace
    {
        // Lifecycle callbacks and the service run on game script fibers. A
        // completed off/on pair must cancel its old cycle even if no service
        // tick happened between the two callbacks.
        std::uint64_t g_HealRevision = 0, g_ArmorRevision = 0;
        class SurvivalToggle : public BoolCommand
        {
            std::uint64_t& m_Revision;
            void OnEnable() override { ++m_Revision; }
            void OnDisable() override { ++m_Revision; }
        public:
            SurvivalToggle(std::string name, std::string label, std::string description, std::uint64_t& revision)
                : BoolCommand(std::move(name), std::move(label), std::move(description)), m_Revision(revision) {}
        };
    }
    static SurvivalToggle _LXAutoHeal{"lxautoheal", "Cura automática", "Recupera a barra útil de vida ao atingir o gatilho. Não revive personagens mortos ou gravemente feridos.", g_HealRevision};
    static ListCommand _LXHealMode{"lxautohealmode", "Modo de cura", "Cura instantânea ou progressiva até o alvo configurado.", {{0, "Instantânea"}, {1, "Progressiva"}}, 0};
    static IntCommand _LXHealTrigger{"lxautohealtrigger", "Gatilho de vida (%)", "Inicia a cura neste percentual da barra útil acima de 100 HP.", 1, 100, 35};
    static IntCommand _LXHealTarget{"lxautohealtarget", "Alvo de vida (%)", "Nunca fica abaixo do gatilho: valores menores usam o gatilho como alvo efetivo.", 1, 100, 100};
    static IntCommand _LXHealPoints{"lxautohealpoints", "HP por etapa", "Pontos de vida por etapa da cura progressiva; respeita o máximo atual do personagem.", 1, 1000, 5};
    static IntCommand _LXHealInterval{"lxautohealinterval", "Intervalo de cura (ms)", "Intervalo mínimo entre tentativas de cura instantânea ou etapas progressivas.", 50, 60000, 250};
    static IntCommand _LXHealCooldown{"lxautohealcooldown", "Pausa entre ciclos (ms)", "Após confirmar o alvo de vida, aguarda antes de iniciar outro ciclo de cura.", 0, 60000, 1000};
    static SurvivalToggle _LXHealArmor{"lxautohealarmor", "Colete com cura instantânea", "Quando uma cura instantânea dispara, também tenta repor o colete até o alvo. Compartilha a pausa do colete automático.", g_ArmorRevision};
    static SurvivalToggle _LXAutoArmor{"lxautoarmor", "Colete automático", "Repõe o colete do personagem local no gatilho configurado, respeitando o alvo e a pausa.", g_ArmorRevision};
    static IntCommand _LXArmorTrigger{"lxautoarmortrigger", "Gatilho de colete (%)", "Inicia a reposição neste percentual do colete máximo ou abaixo dele.", 0, 100, 20};
    static IntCommand _LXArmorTarget{"lxautoarmortarget", "Alvo de colete (%)", "Alvo percentual; nunca reduz o colete existente nem fica abaixo do gatilho efetivo.", 1, 100, 100};
    static IntCommand _LXArmorCooldown{"lxautoarmorcooldown", "Pausa do colete (ms)", "Intervalo mínimo entre tentativas de reposição de colete, incluindo cura instantânea vinculada.", 50, 60000, 1000};

    namespace
    {
        namespace Plan = SurvivalPlan;
        Plan::Context ReadSurvivalContext()
        {
            Plan::Context context;
            if (!g_Running || NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) return context;
            const int player = PLAYER::PLAYER_ID();
            if (player < 0 || player >= 32) return context;
            const int ped = PLAYER::PLAYER_PED_ID();
            if (!ped || !ENTITY::DOES_ENTITY_EXIST(ped) || !ENTITY::IS_ENTITY_A_PED(ped)
                || ENTITY::IS_ENTITY_DEAD(ped, false) || PLAYER::IS_PLAYER_DEAD(player)
                || PED::IS_PED_DEAD_OR_DYING(ped, true) || PED::IS_PED_FATALLY_INJURED(ped)) return context;
            const auto model = ENTITY::GET_ENTITY_MODEL(ped);
            if (!model || !STREAMING::IS_MODEL_A_PED(model)) return context;
            if (NETWORK::NETWORK_GET_ENTITY_IS_NETWORKED(ped) && !NETWORK::NETWORK_HAS_CONTROL_OF_ENTITY(ped)) return context;
            context.identity = {ped, model, ENTITY::GET_ENTITY_MAX_HEALTH(ped), PLAYER::GET_PLAYER_MAX_ARMOUR(player),
                static_cast<bool>(NETWORK::NETWORK_IS_SESSION_ACTIVE() && NETWORK::NETWORK_IS_SESSION_STARTED())};
            context.health = ENTITY::GET_ENTITY_HEALTH(ped);
            context.armor = PED::GET_PED_ARMOUR(ped);
            context.usable = true;
            return context;
        }

        class SurvivalService : public LoopedCommand
        {
            Plan::HealPlanner m_Heal;
            Plan::ArmorPlanner m_Armor;
            std::uint64_t m_HealRevision = 0, m_ArmorRevision = 0;
            void OnCall() override {} // Internal service, not a user toggle.
            void OnDisable() override { m_Heal.Reset(); m_Armor.Reset(); }
            void OnTick() override
            {
                if (m_HealRevision != g_HealRevision) { m_Heal.Reset(); m_HealRevision = g_HealRevision; }
                if (m_ArmorRevision != g_ArmorRevision) { m_Armor.Reset(); m_ArmorRevision = g_ArmorRevision; }
                const bool heal = _LXAutoHeal.GetState() && _LXAutoHeal.IsReady();
                const bool armor = _LXAutoArmor.GetState() && _LXAutoArmor.IsReady();
                if (!g_Running || (!heal && !armor)) { m_Heal.Reset(); m_Armor.Reset(); return; }
                const Plan::HealSettings healSettings{static_cast<Plan::HealMode>(_LXHealMode.GetState()),
                    _LXHealTrigger.GetState(), _LXHealTarget.GetState(), _LXHealPoints.GetState(),
                    _LXHealInterval.GetState(), _LXHealCooldown.GetState()};
                const Plan::ArmorSettings armorSettings{_LXArmorTrigger.GetState(), _LXArmorTarget.GetState(), _LXArmorCooldown.GetState()};
                const bool linkedArmor = heal && healSettings.mode == Plan::HealMode::Instant && _LXHealArmor.GetState();
                if (!heal) m_Heal.Reset();
                if (!armor && !linkedArmor) m_Armor.Reset();
                const auto context = ReadSurvivalContext();
                const auto now = Plan::Clock::now();
                bool instantTriggered = false;
                if (heal)
                    if (const auto health = m_Heal.Tick(context, healSettings, now))
                    {
                        const auto live = ReadSurvivalContext();
                        if (_LXAutoHeal.GetState() && _LXAutoHeal.IsReady() && Plan::MayApplyHealth(context.identity, live, *health))
                        {
                            ENTITY::SET_ENTITY_HEALTH(context.identity.ped, *health, 0, 0);
                            instantTriggered = healSettings.mode == Plan::HealMode::Instant;
                        }
                    }
                if (armor || linkedArmor)
                    if (const auto value = m_Armor.Tick(context, armorSettings, now, armor || instantTriggered, linkedArmor && instantTriggered))
                    {
                        const auto live = ReadSurvivalContext();
                        const bool stillEnabled = (_LXAutoArmor.GetState() && _LXAutoArmor.IsReady())
                            || (instantTriggered && _LXAutoHeal.GetState() && _LXHealArmor.GetState());
                        if (stillEnabled && Plan::MayApplyArmor(context.identity, live, *value)) PED::SET_PED_ARMOUR(context.identity.ped, *value);
                    }
            }
        public:
            SurvivalService() : LoopedCommand("lxsurvivalservice", "", "") { m_State = true; }
            bool ShouldSaveState() const override { return false; }
        } g_LXSurvivalService;
        // Command callbacks and this service run on the existing game script
        // fibers. Rendering only edits command values; it never calls natives.
    }
}
