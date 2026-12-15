#pragma once

#include <memory_resource>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

// The matcher borrows the pattern. Keep its characters unchanged at the same
// addresses and keep the supplied memory resource alive for the matcher’s lifetime.
// Construct a new matcher for a different pattern. Moving leaves the source empty.
template<class Char>
class BmhPattern
{
    std::basic_string_view<Char> pattern;
    std::pmr::unordered_map<Char, std::size_t> shifts;

public:
    BmhPattern(std::basic_string_view<Char> p, std::pmr::memory_resource* memory)
        : pattern(p), shifts(memory)
    {
        for (std::size_t i = 1; i < p.size(); ++i)
            shifts[p[i - 1]] = p.size() - i;
    }

    BmhPattern(const BmhPattern&) = default;
    BmhPattern(BmhPattern&& other) noexcept
        : pattern(other.pattern), shifts(std::move(other.shifts))
    {
        other.pattern = {};
    }
    BmhPattern& operator=(const BmhPattern&) = delete;
    BmhPattern& operator=(BmhPattern&&) = delete;

    std::vector<std::size_t> search(std::basic_string_view<Char> text) const
    {
        std::vector<std::size_t> matches;
        const std::size_t m = pattern.size();
        if (m == 0 || m > text.size())
            return matches;
        for (std::size_t pos = 0; pos <= text.size() - m;)
        {
            std::size_t j = m;
            while (j && pattern[j - 1] == text[pos + j - 1])
                --j;
            if (j == 0)
            {
                matches.push_back(pos++);
                continue;
            }
            auto shift = shifts.find(text[pos + m - 1]);
            pos += shift == shifts.end() ? m : shift->second;
        }
        return matches;
    }
};

std::vector<std::size_t> bmhSearch(const std::string& text, const std::string& pattern);
