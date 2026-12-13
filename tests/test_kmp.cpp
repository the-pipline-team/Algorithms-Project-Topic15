#include <iostream>
#include "kmp.h"

int main()
{
    std::string text = "abcabcabc";
    std::string pattern = "abc";

    auto matches = kmpSearch(text, pattern);

    std::cout << "Matches: ";

    for (int pos : matches)
    {
        std::cout << pos << " ";
    }

    std::cout << std::endl;

    return 0;
}