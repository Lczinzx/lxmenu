#pragma once
#include <string>

namespace YimMenu
{
    class LoopedCommand
    {
    protected:
        bool m_State = false;
        virtual void OnCall() = 0;
        virtual void OnTick() = 0;
    public:
        LoopedCommand(std::string, std::string, std::string) {}
        virtual ~LoopedCommand() = default;
        virtual bool ShouldSaveState() const { return true; }
        void Tick() { OnTick(); }
    };
}
