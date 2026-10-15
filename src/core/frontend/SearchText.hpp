#pragma once
#include <string>
#include <string_view>
#include <utility>

namespace YimMenu
{
    inline std::string NormalizeSearch(std::string text)
    {
        constexpr std::pair<std::string_view, std::string_view> accents[] = {
            {"á", "a"}, {"à", "a"}, {"ã", "a"}, {"â", "a"}, {"Á", "a"}, {"À", "a"}, {"Ã", "a"}, {"Â", "a"},
            {"é", "e"}, {"ê", "e"}, {"É", "e"}, {"Ê", "e"}, {"í", "i"}, {"Í", "i"},
            {"ó", "o"}, {"ô", "o"}, {"õ", "o"}, {"Ó", "o"}, {"Ô", "o"}, {"Õ", "o"},
            {"ú", "u"}, {"ü", "u"}, {"Ú", "u"}, {"Ü", "u"}, {"ç", "c"}, {"Ç", "c"}};
        for (const auto& [from, to] : accents)
            for (size_t pos = 0; (pos = text.find(from, pos)) != std::string::npos; pos += to.size()) text.replace(pos, from.size(), to);
        for (auto& c : text) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        return text;
    }
    inline bool MatchesSearch(const std::string& text, const std::string& query)
    {
        const auto source = NormalizeSearch(text), needle = NormalizeSearch(query);
        size_t start = 0;
        while (start < needle.size())
        {
            const auto end = needle.find(' ', start);
            const auto word = needle.substr(start, end == std::string::npos ? end : end - start);
            if (!source.contains(word)) return false;
            if (end == std::string::npos) break;
            start = end + 1;
        }
        return true;
    }
}
