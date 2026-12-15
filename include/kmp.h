#pragma once

#include <memory_resource>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The matcher borrows the pattern. Keep its characters unchanged at the same
// addresses and keep the supplied memory resource alive for the matcher’s lifetime.
// Construct a new matcher for a different pattern. Moving leaves the source empty.
template<class Char>
class KmpPattern
{
    std::basic_string_view<Char> pattern;
    std::pmr::vector<std::size_t> lps;

public:
    KmpPattern(std::basic_string_view<Char> p, std::pmr::memory_resource* memory)
        : pattern(p), lps(p.size(), 0, memory)
    {
        std::size_t length = 0;
        for (std::size_t i = 1; i < p.size(); ++i)
        {
            while (length && p[i] != p[length])
                length = lps[length - 1];
            if (p[i] == p[length])
                ++length;
            lps[i] = length;
        }
    }

    KmpPattern(const KmpPattern&) = default;
    KmpPattern(KmpPattern&& other) noexcept
        : pattern(other.pattern), lps(std::move(other.lps))
    {
        other.pattern = {};
    }
    KmpPattern& operator=(const KmpPattern&) = delete;
    KmpPattern& operator=(KmpPattern&&) = delete;

    std::vector<std::size_t> search(std::basic_string_view<Char> text) const
    {
        std::vector<std::size_t> matches;
        if (pattern.empty())
            return matches;
        std::size_t j = 0;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            while (j && text[i] != pattern[j])
                j = lps[j - 1];
            if (text[i] == pattern[j])
                ++j;
            if (j == pattern.size())
            {
                matches.push_back(i + 1 - j);
                j = lps[j - 1];
            }
        }
        return matches;
    }
};

std::vector<std::size_t> kmpSearch(const std::string& text, const std::string& pattern);
