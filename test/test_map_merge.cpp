#include "../include/map.hpp"
#include <iostream>
using namespace gyx;

int main()
{
    map<const char *, int> mp1{{"abc", 1}, {"d", 2}, {"a", 3}};
    map<const char *, int> mp2{{"a", 2}, {"f", 4}, {"d", 2}, {"hhh", 6}};
    for (auto i : mp1)
    {
        std::cout << i.first << ": " << i.second << "\t";
    }
    std::cout << "\n";

    for (auto i : mp2)
    {
        std::cout << i.first << ": " << i.second << "\t";
    }
    std::cout << "\n";

    mp1.merge(mp2);

    for (auto i : mp1)
    {
        std::cout << i.first << ": " << i.second << "\t";
    }
    std::cout << "\n";

    for (auto i : mp2)
    {
        std::cout << i.first << ": " << i.second << "\t";
    }
    std::cout << "\n";
}
