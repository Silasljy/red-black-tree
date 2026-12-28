#include "../include/red_black_tree.hpp"
#include <iostream>

using namespace gyx;

int main()
{
    int a1[] = {7, 6, 8, 5, 3, 10};
    int a2[] = {2, 8, 10, 100};
    red_black_tree<int> rbt1;
    for (auto i : a1)
    {
        rbt1.insert(i);
    }
    red_black_tree<int> rbt2;
    for (auto i : a2)
    {
        rbt2.insert(i);
    }

    for (auto i : rbt1)
    {
        std::cout << i << " ";
    }
    std::cout << "\n";
    for (auto i : rbt2)
    {
        std::cout << i << " ";
    }
    std::cout << "\n";
    rbt1.merge_with(rbt2);
    for (auto i : rbt1)
    {
        std::cout << i << " ";
    }
    std::cout << "\n";
    for (auto i : rbt2)
    {
        std::cout << i << " ";
    }
}
