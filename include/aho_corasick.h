#pragma once

#include <memory_resource>
#include <queue>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Hash transitions have expected constant lookup time. Trie insertion takes
// O(M) expected time for M input symbols. Sparse failure-link construction
// takes O(edges * maximum pattern length) expected time as a conservative
// bound. Search takes O(text length + reported matches) expected time.
template<class Char>
class BasicAhoCorasick
{
    struct Node
    {
        explicit Node(std::pmr::memory_resource* resource) : next(resource), ids(resource) {}
        Node(Node&&) noexcept = default;
        std::pmr::unordered_map<Char, std::size_t> next;
        std::pmr::vector<int> ids;
        std::size_t fail = 0;
        std::size_t output = 0; // nearest terminal proper suffix, or root
        std::size_t depth = 0;
    };

    std::pmr::memory_resource* memory;
    std::pmr::vector<Node> trie;
    std::pmr::unordered_set<int> usedIds;
    bool built = false;

    std::size_t advance(std::size_t state, Char c) const
    {
        for (;;)
        {
            auto it = trie[state].next.find(c);
            if (it != trie[state].next.end())
                return it->second;
            if (!state)
                return 0;
            state = trie[state].fail;
        }
    }

public:
    explicit BasicAhoCorasick(std::pmr::memory_resource* resource = std::pmr::get_default_resource())
        : memory(resource), trie(resource), usedIds(resource)
    {
        trie.emplace_back(memory);
    }

    void addPattern(std::basic_string_view<Char> pattern, int id)
    {
        if (pattern.empty())
            return;
        if (id < 0 || !usedIds.insert(id).second)
            throw std::invalid_argument("pattern ID must be nonnegative and unique");

        const auto originalSize = trie.size();
        std::size_t state = 0;
        std::size_t branchParent = 0;
        Char branchSymbol{};
        bool attached = false;
        try
        {
            for (Char c : pattern)
            {
                auto edge = trie[state].next.find(c);
                if (edge != trie[state].next.end())
                {
                    state = edge->second;
                    continue;
                }
                const auto child = trie.size();
                trie.emplace_back(memory);
                trie[child].depth = trie[state].depth + 1;
                trie[state].next.emplace(c, child);
                if (child == originalSize)
                {
                    branchParent = state;
                    branchSymbol = c;
                    attached = true;
                }
                state = child;
            }
            trie[state].ids.push_back(id);
        }
        catch (...)
        {
            // All new nodes form a single branch. Restore the previous graph
            // so an already-built automaton can keep using its failure links.
            if (attached)
                trie[branchParent].next.erase(branchSymbol);
            while (trie.size() > originalSize)
                trie.pop_back();
            usedIds.erase(id);
            throw;
        }
        built = false;
    }

    void buildFailureLinks()
    {
        std::queue<std::size_t> pending;
        for (auto edge : trie[0].next)
            pending.push(edge.second);
        while (!pending.empty())
        {
            auto state = pending.front();
            pending.pop();
            for (auto edge : trie[state].next)
            {
                auto& child = trie[edge.second];
                auto fail = advance(trie[state].fail, edge.first);
                child.fail = fail;
                child.output = trie[fail].ids.empty() ? trie[fail].output : fail;
                pending.push(edge.second);
            }
        }
        built = true;
    }

    // Positions are offsets in input units (bytes or code points).
    std::vector<std::pair<int, std::size_t>> search(std::basic_string_view<Char> text)
    {
        if (!built)
            buildFailureLinks();
        std::vector<std::pair<int, std::size_t>> matches;
        std::size_t state = 0;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            state = advance(state, text[i]);
            for (auto node = state; node; node = trie[node].output)
                for (int id : trie[node].ids)
                    matches.emplace_back(id, i + 1 - trie[node].depth);
        }
        return matches;
    }
};

using AhoCorasick = BasicAhoCorasick<char>;

extern template class BasicAhoCorasick<char>;
extern template class BasicAhoCorasick<char32_t>;
