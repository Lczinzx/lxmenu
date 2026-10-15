#pragma once
#include "BoolCommand.hpp"
#include "IntCommand.hpp"
#include "FloatCommand.hpp"
#include "ListCommand.hpp"
#include "ColorCommand.hpp"
#include "Vector3Command.hpp"
#include "StringCommand.hpp"
#include "NumericState.hpp"

namespace YimMenu::RuntimeProfile
{
    inline int Order(Command* command)
    {
        const auto name = command->GetName();
        // These existing selectors rebuild/reset weapon and vehicle choices.
        return name == "diamondcasinoheistgunman" || name == "diamondcasinoheistapproach" || name == "diamondcasinoheistdriver" ? 0 : 1;
    }
    inline bool Supports(Command* command)
    {
        return command->ShouldSaveState() && (dynamic_cast<BoolCommand*>(command)
            || dynamic_cast<IntCommand*>(command) || dynamic_cast<FloatCommand*>(command)
            || dynamic_cast<ListCommand*>(command) || dynamic_cast<ColorCommand*>(command)
            || dynamic_cast<Vector3Command*>(command) || dynamic_cast<StringCommand*>(command));
    }
    // Validate the entire plan before invoking setters. Never invoke action commands.
    inline std::function<void()> Prepare(Command* command, const nlohmann::json& value)
    {
        if (auto* c = dynamic_cast<BoolCommand*>(command); c && value.is_boolean())
            return c->GuardCallback([c, v = value.get<bool>()] { if (c->GetState() != v) c->SetState(v); });
        if (auto* c = dynamic_cast<IntCommand*>(command); c && value.is_number())
            if (auto v = ReadCommandInteger(value.get<double>(), c->GetMinimum(), c->GetMaximum()))
                return c->GuardCallback([c, v = *v] { if (c->GetState() != v) c->SetState(v); });
        if (auto* c = dynamic_cast<FloatCommand*>(command); c && value.is_number())
            if (auto v = ReadCommandFloat(value.get<double>(), c->GetMinimum(), c->GetMaximum()))
                return c->GuardCallback([c, v = *v] { if (c->GetState() != v) c->SetState(v); });
        if (auto* c = dynamic_cast<ListCommand*>(command); c && value.is_number_integer())
        {
            const auto list = c->GetList();
            if (auto v = ReadCommandInteger(value.get<double>(), {}, {}); v &&
                (list.empty() || std::ranges::any_of(list, [&](const auto& item) { return item.first == *v; })))
                return c->GuardCallback([c, v = *v] { c->ApplyProfileState(v); });
        }
        if (auto* c = dynamic_cast<ColorCommand*>(command))
            if (auto v = ReadCommandComponents<4>(value, {"r", "g", "b", "a"}, true))
                return c->GuardCallback([c, v = *v] { c->SetState({v[0], v[1], v[2], v[3]}); });
        if (auto* c = dynamic_cast<Vector3Command*>(command))
            if (auto v = ReadCommandComponents<3>(value, {"x", "y", "z"}))
                return c->GuardCallback([c, v = *v] { c->SetState({v[0], v[1], v[2]}); });
        if (auto* c = dynamic_cast<StringCommand*>(command); c && value.is_string() && value.get_ref<const std::string&>().size() <= 4096)
            return c->GuardCallback([c, v = value.get<std::string>()] { if (c->GetString() != v) c->SetStringValue(v); });
        throw std::invalid_argument("Valor incompatível no perfil: " + command->GetName());
    }
    inline void Apply(const std::vector<Command*>& commands, const nlohmann::json& state)
    {
        if (!state.is_object()) throw std::invalid_argument("Estrutura de perfil inválida");
        std::vector<std::pair<int, std::function<void()>>> plan;
        for (auto* command : commands)
            if (Supports(command) && state.contains(command->GetName()))
                plan.emplace_back(Order(command), Prepare(command, state[command->GetName()]));
        std::ranges::stable_sort(plan, {}, &decltype(plan)::value_type::first);
        for (auto& [order, apply] : plan) apply();
    }
}
