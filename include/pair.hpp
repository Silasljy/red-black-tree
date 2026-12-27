#ifndef GYX_MY_STL_PAIR_HPP
#define GYX_MY_STL_PAIR_HPP

#include "utility.hpp"
#include <utility>
#include <tuple>

namespace gyx
{

    struct piecewise_construct_t // 分段构造标签，用于调用分段构造
    {
    };

    template <typename T, typename U>
    struct pair
    {
        T first;
        U second;

        pair() : first(), second() {}
        ~pair() {}

        template <typename... Args1, typename... Args2>
        pair(piecewise_construct_t, std::tuple<Args1...> first_args, std::tuple<Args2...> second_args)
            : first(std::make_from_tuple<T>(std::move(first_args))),
              second(std::make_from_tuple<U>(std::move(second_args))) {} // 分段构造，传两个参数包，分别就地构造

        template <typename X, typename Y>
        pair(X &&x, Y &&y) : first(std::forward<X>(x)), second(std::forward<Y>(y)) {}

        pair(const pair &other) : first(other.first), second(other.second) {}
        pair(pair &&other) noexcept : first(gyx::move(other.first)), second(gyx::move(other.second)) {}

        pair &operator=(const pair &other)
        {
            if (this != &other)
            {
                first = other.first;
                second = other.second;
            }
            return *this;
        }
        pair &operator=(pair &&other) noexcept
        {
            if (this != &other)
            {
                first = gyx::move(other.first);
                second = gyx::move(other.second);
            }
            return *this;
        }

        bool operator==(const pair &other) const
        {
            return first == other.first && second == other.second;
        }

        bool operator<(const pair &other) const
        {
            return (first < other.first) || (first == other.first && second < other.second);
        }
    };

} // namespace gyx

#endif
