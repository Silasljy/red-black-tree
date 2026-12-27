#ifndef GYX_MY_STL_UTILITY_HPP
#define GYX_MY_STL_UTILITY_HPP

#include <utility>

namespace gyx
{
    // 去引用
    template <typename T>
    struct RemoveRef
    {
        using type = T;
    };

    template <typename T>
    struct RemoveRef<T &>
    {
        using type = T;
    };

    template <typename T>
    struct RemoveRef<T &&>
    {
        using type = T;
    };

    template <typename T>
    constexpr typename RemoveRef<T>::type &&move(T &&val) noexcept
    {
        return static_cast<typename RemoveRef<T>::type &&>(val);
    }

    template <typename T>
    void swap(T &a, T &b)
    {
        T tmp = gyx::move(a);
        a = gyx::move(b);
        b = gyx::move(tmp);
    }

    template <typename T = void>
    struct less
    {
        constexpr bool operator()(const T &a, const T &b) const
        {
            return a < b;
        }
    };

    // 对void版本特化
    template <>
    struct less<void>
    {
        template <typename T, typename U>
        constexpr auto operator()(T &&a, U &&b) const -> decltype(std::forward<T>(a) < std::forward<U>(b))
        {
            return std::forward<T>(a) < std::forward<U>(b);
        }
    };

    template <typename T = void>
    struct greater
    {
        constexpr bool operator()(const T &a, const T &b) const
        {
            return a > b;
        }
    };

    // 对void版本特化
    template <>
    struct greater<void>
    {
        template <typename T, typename U>
        constexpr auto operator()(T &&a, U &&b) const -> decltype(std::forward<T>(a) > std::forward<U>(b))
        {
            return std::forward<T>(a) > std::forward<U>(b);
        }
    };

    template <typename T, typename Cmp_type = less<>>
    constexpr const T &max(const T &a, const T &b, Cmp_type cmp = {}) { return cmp(a, b) ? b : a; }

    template <typename T, typename Cmp_type = less<>>
    constexpr const T &min(const T &a, const T &b, Cmp_type cmp = {}) { return cmp(a, b) ? a : b; }

    template <typename T, T v>
    struct integral_constant // 编译期整数常量包装类
    {
        static constexpr T value = v; // 静态成员，包装的编译期常数
        using value_type = T;
        using type = integral_constant;
        constexpr operator value_type() const noexcept { return value; }
        constexpr value_type operator()() const noexcept { return value; }
    };

    using true_type = integral_constant<bool, true>;
    using false_type = integral_constant<bool, false>;

    template <typename T, typename U>
    struct is_same : public false_type
    {
    };

    template <typename T>
    struct is_same<T, T> : public true_type // 类型相同的特化版本
    {
    };

    template <typename T, typename U>
    inline constexpr bool is_same_v = is_same<T, U>::value;

    template <bool condition, typename T = void>
    struct enable_if
    {
    };

    template <typename T>
    struct enable_if<true, T> // condition为true的特化版本
    {
        using type = T;
    };

    template <bool condition, typename T = void>
    using enable_if_t = typename enable_if<condition, T>::type;

} // namespace gyx

#endif
