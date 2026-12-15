#include "bmh.h"

std::vector<std::size_t> bmhSearch(const std::string& text, const std::string& pattern)
{
    return BmhPattern<char>(pattern, std::pmr::get_default_resource()).search(text);
}
