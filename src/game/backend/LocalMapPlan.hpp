#pragma once
#include <pugixml.hpp>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace YimMenu::LocalMapPlan
{
    inline constexpr std::size_t MaxBytes = 2 * 1024 * 1024, MaxObjects = 250;
    struct Placement
    {
        std::uint32_t model{};
        float x{}, y{}, z{}, pitch{}, roll{}, yaw{};
        bool dynamic{}, frozen{true}, visible{true}, gravity{true}, collision{true};
        int opacity{255};
        int textureVariation{}; // 0 preserves the model's creation default.
    };
    struct Plan { std::vector<Placement> objects; };
    struct Owned { int handle{}; std::uint32_t model{}; };

    inline void ValidatePlacement(const Placement& item)
    {
        if (!item.model) throw std::runtime_error("Modelo vazio.");
        if (!std::isfinite(item.x) || !std::isfinite(item.y) || !std::isfinite(item.z)
            || !std::isfinite(item.pitch) || !std::isfinite(item.roll) || !std::isfinite(item.yaw))
            throw std::runtime_error("Posição/rotação não finita.");
        if (std::max({std::abs(item.x), std::abs(item.y), std::abs(item.z)}) > 1000000.f
            || std::max({std::abs(item.pitch), std::abs(item.roll), std::abs(item.yaw)}) > 360000.f)
            throw std::runtime_error("Posição/rotação fora do limite.");
        if (item.opacity < 0 || item.opacity > 255) throw std::runtime_error("Opacidade deve estar entre 0 e 255.");
        if (item.textureVariation < 0 || item.textureVariation > 15) throw std::runtime_error("Variação de textura deve estar entre 0 e 15.");
    }
    inline void Validate(const Plan& plan)
    {
        if (plan.objects.empty() || plan.objects.size() > MaxObjects) throw std::runtime_error("Use de 1 a 250 objetos por importação.");
        for (const auto& item : plan.objects) ValidatePlacement(item);
    }

    inline std::string_view Trim(std::string_view value)
    {
        const auto first = value.find_first_not_of(" \r\n\t");
        if (first == value.npos) return {};
        return value.substr(first, value.find_last_not_of(" \r\n\t") - first + 1);
    }
    template<class T> T Number(std::string_view text, int base = 10)
    {
        text = Trim(text);
        if (text.empty()) throw std::runtime_error("Número XML inválido.");
        T result{};
        std::from_chars_result parsed;
        if constexpr (std::is_floating_point_v<T>) parsed = std::from_chars(text.data(), text.data() + text.size(), result);
        else parsed = std::from_chars(text.data(), text.data() + text.size(), result, base);
        if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size())
            throw std::runtime_error("Número XML inválido.");
        if constexpr (std::is_floating_point_v<T>) if (!std::isfinite(result)) throw std::runtime_error("Coordenada não finita.");
        return result;
    }
    inline pugi::xml_node Block(pugi::xml_node node, const char* name, bool required = false)
    {
        auto value = node.child(name);
        if (value && value.next_sibling(name)) throw std::runtime_error("Campo XML duplicado.");
        if (required && !value) throw std::runtime_error(std::string("Campo ausente: ") + name);
        return value;
    }
    inline pugi::xml_node Single(pugi::xml_node node, const char* name, bool required = false)
    {
        const auto value = Block(node, name, required);
        bool textSeen = false;
        for (const auto child : value.children())
        {
            if ((child.type() != pugi::node_pcdata && child.type() != pugi::node_cdata) || textSeen)
                throw std::runtime_error("Campo XML deve conter um único valor de texto.");
            textSeen = true;
        }
        return value;
    }
    inline bool BoolText(std::string_view text)
    {
        text = Trim(text);
        if (text == "true" || text == "1") return true;
        if (text == "false" || text == "0") return false;
        throw std::runtime_error("Booleano XML inválido.");
    }
    inline bool Flag(pugi::xml_node node, const char* name, bool fallback)
    {
        const auto value = Single(node, name);
        return value ? BoolText(value.child_value()) : fallback;
    }
    inline Plan Parse(std::string_view xml)
    {
        if (xml.empty() || xml.size() > MaxBytes || xml.find('\0') != xml.npos) throw std::runtime_error("Use XML UTF-8 de até 2 MiB.");
        pugi::xml_document doc;
        const auto parsed = doc.load_buffer(xml.data(), xml.size(), pugi::parse_default | pugi::parse_doctype, pugi::encoding_utf8);
        if (!parsed) throw std::runtime_error("XML malformado.");
        // Bounded iterative walk; no XPath, external entities or recursive call stack.
        std::vector<std::pair<pugi::xml_node, unsigned>> todo{{doc, 0}};
        std::size_t nodes = 0;
        while (!todo.empty())
        {
            const auto [node, depth] = todo.back(); todo.pop_back();
            if (++nodes > 50000 || depth > 32 || node.type() == pugi::node_doctype) throw std::runtime_error("Estrutura XML não permitida.");
            for (auto child : node.children()) todo.emplace_back(child, depth + 1);
        }
        auto root = doc.document_element();
        if (std::string_view(root.name()) != "SpoonerPlacements" || root.next_sibling()) throw std::runtime_error("Esperado um único SpoonerPlacements.");
        Plan plan;
        for (auto node : root.children("Placement"))
        {
            if (plan.objects.size() == MaxObjects) throw std::runtime_error("Limite: 250 objetos por importação.");
            if (Number<int>(Single(node, "Type", true).child_value()) != 3) throw std::runtime_error("Este importador aceita somente objetos (Type 3); veículos e personagens não são importados.");
            auto hash = Trim(Single(node, "ModelHash", true).child_value());
            Placement item;
            item.model = hash.starts_with("0x") || hash.starts_with("0X") ? Number<std::uint32_t>(hash.substr(2), 16) : Number<std::uint32_t>(hash);
            if (!item.model) throw std::runtime_error("Modelo vazio.");
            auto attachment = Block(node, "Attachment");
            if (attachment)
            {
                const auto isAttached = attachment.attribute("isAttached");
                for (auto attribute = isAttached.next_attribute(); attribute; attribute = attribute.next_attribute())
                    if (std::string_view(attribute.name()) == "isAttached") throw std::runtime_error("Atributo de anexo duplicado.");
            }
            if (attachment && (!attachment.attribute("isAttached") || BoolText(attachment.attribute("isAttached").value()))) throw std::runtime_error("Objetos com anexos não são suportados nesta etapa.");
            const auto properties = Block(node, "ObjectProperties");
            if (auto texture = Single(properties, "TextureVariation")) item.textureVariation = Number<int>(texture.child_value());
            auto position = Block(node, "PositionRotation", true);
            item.x = Number<float>(Single(position, "X", true).child_value());
            item.y = Number<float>(Single(position, "Y", true).child_value());
            item.z = Number<float>(Single(position, "Z", true).child_value());
            item.pitch = Number<float>(Single(position, "Pitch", true).child_value());
            item.roll = Number<float>(Single(position, "Roll", true).child_value());
            item.yaw = Number<float>(Single(position, "Yaw", true).child_value());
            item.dynamic = Flag(node, "Dynamic", false);
            item.frozen = Flag(node, "FrozenPos", true);
            item.visible = Flag(node, "IsVisible", true);
            item.gravity = Flag(node, "HasGravity", true);
            // Menyoo's file format writes this field as !collisionEnabled.
            item.collision = !Flag(node, "IsCollisionProof", false);
            if (auto alpha = Single(node, "OpacityLevel")) item.opacity = Number<int>(alpha.child_value());
            ValidatePlacement(item);
            item.pitch = std::remainder(item.pitch, 360.f); item.roll = std::remainder(item.roll, 360.f); item.yaw = std::remainder(item.yaw, 360.f);
            plan.objects.push_back(item);
        }
        Validate(plan);
        return plan;
    }

    // The native supports paint variants 0..15; availability still depends on
    // the model. Keep legacy/default XML0 unchanged and require readback for
    // every newly supported non-default variant.
    template<class Current, class Get, class Set>
    bool ApplyTexture(int variation, Current current, Get get, Set set)
    {
        if (variation < 0 || variation > 15 || !current()) return false;
        if (!variation) return true;
        const int old = get();
        if (old < 0 || old > 15 || !current()) return false;
        set(variation);
        return current() && get() == variation;
    }

    template<class Backend> void Cleanup(std::vector<Owned>& objects, Backend& backend)
    {
        std::erase_if(objects, [&](const Owned& object) { return backend.Remove(object); });
    }
    // The same transaction is used by the native adapter and offline fault tests.
    // Pending resources remain visible to explicit script-thread lifecycle cleanup.
    // Do not rely on stack unwinding or native calls from static DLL destruction.
    template<class Backend> void Import(const Plan& plan, std::vector<Owned>& owned, std::vector<Owned>& pending, std::uint32_t& requested, Backend& backend)
    {
        Validate(plan);
        if (owned.size() > MaxObjects || plan.objects.size() > MaxObjects - owned.size() || !pending.empty() || requested) throw std::runtime_error("Remova objetos existentes para respeitar o limite de 250.");
        for (const auto& item : plan.objects) if (!backend.ValidModel(item.model)) throw std::runtime_error("O arquivo contém modelo indisponível ou que não é objeto.");
        if (!backend.Current()) throw std::runtime_error("Importação cancelada durante a validação.");
        // No vector allocation may occur after Create and before the new handle
        // is visible to cleanup, or during the final transfer into owned.
        owned.reserve(owned.size() + plan.objects.size());
        pending.reserve(plan.objects.size());
        try
        {
            for (const auto& item : plan.objects)
            {
                if (!backend.Current()) throw std::runtime_error("Importação cancelada por troca de personagem/sessão.");
                const auto start = backend.Now();
                if (!backend.Loaded(item.model)) { requested = item.model; backend.Request(requested); }
                while (true)
                {
                    if (!backend.Current()) throw std::runtime_error("Importação cancelada.");
                    if (backend.Loaded(item.model)) break;
                    if (backend.Now() - start >= std::chrono::seconds(5)) throw std::runtime_error("O modelo não carregou em 5 segundos.");
                    backend.Yield();
                }
                const auto handle = backend.Create(item);
                if (!handle) throw std::runtime_error("Não foi possível criar o objeto local.");
                pending.push_back({handle, item.model});
                if (!backend.Configure(pending.back(), item)) throw std::runtime_error("A posição do objeto não foi confirmada.");
                if (requested) { backend.Release(requested); requested = 0; }
            }
            if (!backend.Current()) throw std::runtime_error("Importação cancelada.");
            owned.insert(owned.end(), pending.begin(), pending.end()); pending.clear();
        }
        catch (...)
        {
            if (requested) { backend.Release(requested); requested = 0; }
            Cleanup(pending, backend);
            throw;
        }
    }
}
