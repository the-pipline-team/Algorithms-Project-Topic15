#pragma once

#include <stdexcept>
#include <string>

// Decode Unicode scalar values. Reject truncated, overlong and surrogate encodings.
inline std::u32string decodeUtf8(const std::string& bytes)
{
    std::u32string result;
    for (std::size_t i = 0; i < bytes.size();)
    {
        unsigned char lead = bytes[i++];
        if (lead < 0x80)
        {
            result.push_back(lead);
            continue;
        }
        if (lead < 0xc2 || lead > 0xf4)
            throw std::invalid_argument("invalid UTF-8 leading byte");
        int remaining = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        char32_t cp = lead & (0x7f >> (remaining + 1));
        char32_t minimum = remaining == 1 ? 0x80 : remaining == 2 ? 0x800 : 0x10000;
        for (int j = 0; j < remaining; ++j)
        {
            if (i == bytes.size() || (static_cast<unsigned char>(bytes[i]) & 0xc0) != 0x80)
                throw std::invalid_argument("invalid UTF-8 continuation");
            cp = (cp << 6) | (static_cast<unsigned char>(bytes[i++]) & 0x3f);
        }
        if (cp < minimum || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
            throw std::invalid_argument("invalid UTF-8 scalar value");
        result.push_back(cp);
    }
    return result;
}
