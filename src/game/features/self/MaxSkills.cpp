#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/CharacterSkills.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
    class MaxSkillCommand : public Command
    {
        int m_Skill;
    public:
        MaxSkillCommand(std::string name, std::string label, std::string description, int skill) :
            Command(name, label, description), m_Skill(skill) {}
    protected:
        void OnCall() override
        {
            int character = -1;
            if (!NETWORK::NETWORK_IS_SESSION_STARTED() || !Self::GetPed()
                || !STATS::STAT_GET_INT("MPPLY_LAST_MP_CHAR"_J, &character, -1))
            {
                Notifications::Show("Atributos", "Entre no Online e aguarde o personagem carregar.", NotificationType::Warning);
                return;
            }
            const auto result = MaximizeCharacterSkills(character, m_Skill, [](const std::string& stat, int value) {
                return STATS::STAT_SET_INT(Joaat(stat), value, true) != 0;
            });
            if (!result)
            {
                Notifications::Show("Atributos", "Não foi possível identificar o personagem ativo.", NotificationType::Error);
                return;
            }
            if (result->accepted == result->attempted)
                Notifications::Show("Atributos", "Atualização dos atributos para 100 aceita pelo jogo. A gravação online depende do sistema de salvamento ativo.", NotificationType::Success);
            else
                Notifications::Show("Atributos", "O jogo recusou a atualização de um ou mais atributos.", NotificationType::Warning);
        }
    };
    static MaxSkillCommand _AllSkills{"lxskillsmax", "Todos os atributos no máximo", "Define os sete atributos do personagem ativo em 100", -1};
    static MaxSkillCommand _Stamina{"lxskillstamina", "Resistência no máximo", "Define a resistência do personagem ativo em 100", 0};
    static MaxSkillCommand _Strength{"lxskillstrength", "Força no máximo", "Define a força do personagem ativo em 100", 1};
    static MaxSkillCommand _Lung{"lxskilllung", "Capacidade pulmonar no máximo", "Define a capacidade pulmonar do personagem ativo em 100", 2};
    static MaxSkillCommand _Driving{"lxskilldriving", "Direção no máximo", "Define a direção do personagem ativo em 100", 3};
    static MaxSkillCommand _Flying{"lxskillflying", "Pilotagem no máximo", "Define a pilotagem do personagem ativo em 100", 4};
    static MaxSkillCommand _Shooting{"lxskillshooting", "Tiro no máximo", "Define a habilidade de tiro do personagem ativo em 100", 5};
    static MaxSkillCommand _Stealth{"lxskillstealth", "Furtividade no máximo", "Define a furtividade do personagem ativo em 100", 6};
}
