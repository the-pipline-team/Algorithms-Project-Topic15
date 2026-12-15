#include "kmp.h"

std::vector<std::size_t> kmpSearch(const std::string& text, const std::string& pattern)
{
    return KmpPattern<char>(pattern, std::pmr::get_default_resource()).search(text);
}
