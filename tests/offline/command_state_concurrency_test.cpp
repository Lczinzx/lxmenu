#include <atomic>
#include <latch>
#include <thread>
#include "runtime_profile_fixture.hpp"

template<typename Base>
struct Observed : Base
{
    using Base::Base;
    std::atomic<int> callbacks{0};
    void OnChange() override
    {
        nlohmann::json snapshot;
        static_cast<YimMenu::Command*>(this)->SaveState(snapshot);
        ++callbacks;
    }
};

bool Uniform(const std::string& value)
{
    return value.empty() || std::ranges::all_of(value, [&](char character) { return character == value.front(); });
}

int main()
{
    using namespace YimMenu;
    Observed<IntCommand> integer("int", "", "", 0, 100, 0);
    Observed<FloatCommand> number("float", "", "", 0.f, 100.f, 0.f);
    Observed<Vector3Command> vector("vector", "", "");
    Observed<ColorCommand> color("color", "", "", ImVec4(0, 0, 0, 0));
    Observed<StringCommand> string("string", "", "");
    Observed<ListCommand> list("list", "", "", {{0, "Inicial"}, {1, "Outra"}}, 0);

    std::vector<std::pair<int, std::string>> retained;
    {
        std::string temporary = "Rótulo temporário";
        list.SetList({{0, temporary.c_str()}, {1, "Outra"}});
        retained = list.GetList();
        temporary.assign(4096, 'x');
    }
    list.SetList({{0, "Substituído"}, {1, "Outra"}});
    check(retained.front().second == "Rótulo temporário", "Uma cópia da lista preserva os rótulos após substituir e liberar a fonte");

    integer.SetState(1);
    number.SetState(1.f);
    vector.SetState({1.f, -1.f, 2.f});
    color.SetState({.5f, .5f, .5f, .5f});
    string.SetStringValue("X");
    list.SetState(1);

    const std::vector<Command*> commands = {&integer, &number, &vector, &color, &string, &list};
    std::latch start(1);
    std::atomic<bool> valid{true};
    std::thread profiles([&] {
        start.wait();
        for (int iteration = 0; iteration < 1000; ++iteration)
        {
            const int value = iteration % 100;
            const float tint = iteration % 2 ? .25f : .75f;
            RuntimeProfile::Apply(commands, {
                {"int", value}, {"float", value + .5f},
                {"vector", {{"x", value}, {"y", -value}, {"z", 2 * value}}},
                {"color", {{"r", tint}, {"g", tint}, {"b", tint}, {"a", tint}}},
                {"string", std::string(512, iteration % 2 ? 'A' : 'B')}, {"list", iteration % 2}});
        }
    });
    std::thread loads([&] {
        start.wait();
        for (int iteration = 0; iteration < 1000; ++iteration)
        {
            const int value = iteration % 100;
            const float tint = iteration % 2 ? .125f : .875f;
            nlohmann::json integerValue = value;
            nlohmann::json floatValue = value + .25f;
            nlohmann::json vectorValue = {{"x", value}, {"y", -value}, {"z", 2 * value}};
            nlohmann::json colorValue = {{"r", tint}, {"g", tint}, {"b", tint}, {"a", tint}};
            nlohmann::json stringValue = std::string(1024, iteration % 2 ? 'C' : 'D');
            nlohmann::json listValue = iteration % 2;
            static_cast<Command*>(&integer)->LoadState(integerValue);
            static_cast<Command*>(&number)->LoadState(floatValue);
            static_cast<Command*>(&vector)->LoadState(vectorValue);
            static_cast<Command*>(&color)->LoadState(colorValue);
            static_cast<Command*>(&string)->LoadState(stringValue);
            std::string label(1024, iteration % 2 ? 'E' : 'F');
            list.SetList({{0, label.c_str()}, {1, "Alternativa"}});
            static_cast<Command*>(&list)->LoadState(listValue);
        }
    });
    std::thread reader([&] {
        start.wait();
        for (int iteration = 0; iteration < 3000; ++iteration)
        {
            const auto coordinates = vector.GetState();
            const auto tint = color.GetState();
            const auto text = string.GetString();
            const auto choices = list.GetList();
            if (coordinates.y != -coordinates.x || coordinates.z != 2 * coordinates.x
                || tint.x != tint.y || tint.x != tint.z || tint.x != tint.w || !Uniform(text)
                || choices.size() != 2 || choices[0].first != 0 || choices[1].first != 1
                || integer.GetState() < 0 || integer.GetState() > 100 || number.GetState() < 0.f || number.GetState() > 100.f)
                valid = false;
            nlohmann::json savedVector, savedColor, savedString;
            static_cast<Command*>(&vector)->SaveState(savedVector);
            static_cast<Command*>(&color)->SaveState(savedColor);
            static_cast<Command*>(&string)->SaveState(savedString);
            if (savedVector["y"].get<float>() != -savedVector["x"].get<float>()
                || savedVector["z"].get<float>() != 2 * savedVector["x"].get<float>()
                || savedColor["r"] != savedColor["g"] || savedColor["r"] != savedColor["b"] || savedColor["r"] != savedColor["a"]
                || !Uniform(savedString.get<std::string>())) valid = false;
        }
    });
    start.count_down();
    profiles.join(); loads.join(); reader.join();
    check(valid, "Perfis, carregamentos e leitores concorrentes preservam valores compostos e textos completos");
    check(integer.callbacks > 0 && number.callbacks > 0 && vector.callbacks > 0 && color.callbacks > 0 && string.callbacks > 0 && list.callbacks > 0,
        "Todos os callbacks podem consultar e serializar o próprio comando sem manter o mutex do setter");

    list.SetList({{8, "Oito"}, {20, "Vinte"}});
    list.SetState(20);
    check(list.GetState() == 20, "Listas não contíguas mantêm seleção e callback após a sincronização");
    list.ApplyProfileState(8);
    check(list.GetState() == 8, "A aplicação síncrona de perfil mantém os callbacks fora do mutex");
}
