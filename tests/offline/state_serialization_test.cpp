#include <atomic>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <nlohmann/json.hpp>
#include "../../src/core/settings/IStateSerializer.hpp"

namespace YimMenu
{
    IStateSerializer::IStateSerializer(const std::string& name) : m_SerComponentName(name), m_IsDirty(false) {}
}

struct Serializer : YimMenu::IStateSerializer
{
    std::atomic<int> value{1};
    std::mutex mutex;
    std::condition_variable changed;
    bool block = false, entered = false, resume = false, fail = false;
    Serializer() : IStateSerializer("concorrencia") {}
    void PauseIfRequested()
    {
        std::unique_lock lock(mutex);
        if (!block) return;
        entered = true;
        changed.notify_one();
        changed.wait(lock, [&] { return resume; });
    }
    void SaveStateImpl(nlohmann::json& state) override
    {
        state = {{"value", value.load()}};
        PauseIfRequested();
        if (fail) throw std::runtime_error("Falha de gravação simulada");
    }
    void LoadStateImpl(nlohmann::json& state) override
    {
        value = state.at("value").get<int>();
        PauseIfRequested();
    }
};

void Check(bool ok, const char* name)
{
    if (!ok) throw std::runtime_error(name);
    std::cout << "PASS " << name << '\n';
}

int main()
{
    Serializer serializer;
    nlohmann::json saved;
    Check(!serializer.IsStateDirty(), "O serializador começa sem alteração pendente");
    serializer.MarkStateDirty();
    serializer.block = true;
    std::thread writer([&] { serializer.SaveState(saved); });
    {
        std::unique_lock lock(serializer.mutex);
        serializer.changed.wait(lock, [&] { return serializer.entered; });
        serializer.value = 2;
        serializer.MarkStateDirty();
        serializer.resume = true;
    }
    serializer.changed.notify_one();
    writer.join();
    Check(saved["value"] == 1 && serializer.IsStateDirty(), "Uma alteração durante a gravação continua pendente após salvar o valor anterior");
    serializer.block = false;
    serializer.SaveState(saved);
    Check(saved["value"] == 2 && !serializer.IsStateDirty(), "A próxima gravação salva o valor atualizado e limpa a pendência");

    serializer.MarkStateDirty();
    serializer.fail = true;
    bool rejected = false;
    try { serializer.SaveState(saved); } catch (const std::runtime_error&) { rejected = true; }
    Check(rejected && serializer.IsStateDirty(), "Uma exceção na gravação não perde a alteração pendente");
    serializer.fail = false;
    serializer.SaveState(saved);
    Check(!serializer.IsStateDirty(), "Uma gravação posterior bem-sucedida confirma a pendência");

    serializer.block = true;
    serializer.entered = serializer.resume = false;
    nlohmann::json restored = {{"value", 3}};
    std::thread loader([&] { serializer.LoadState(restored); });
    {
        std::unique_lock lock(serializer.mutex);
        serializer.changed.wait(lock, [&] { return serializer.entered; });
        serializer.value = 4;
        serializer.MarkStateDirty();
        serializer.resume = true;
    }
    serializer.changed.notify_one();
    loader.join();
    Check(serializer.value == 4 && serializer.IsStateDirty(), "Uma alteração durante o carregamento também permanece pendente");
    serializer.block = false;
    serializer.SaveState(saved);
    Check(saved["value"] == 4 && !serializer.IsStateDirty(), "O estado alterado durante a restauração pode ser salvo integralmente");
}
