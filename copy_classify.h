#pragma once
#include <utility>
#include <tuple>
#include <ranges>
#include <concepts>
#include <type_traits>
namespace Yc
{
    namespace ranges
    {
        template <class I, class... Os>
        struct in_outs_result
        {
            [[no_unique_address]] I in;
            std::tuple<Os...> outs;
            template<class I2, class... O2s>
            constexpr operator in_outs_result<I2, O2s...>()const&
            {
                return { in, outs };
            }
            template<class I2, class... O2s>
            constexpr operator in_outs_result<I2, O2s...>()&&
            {
                return { std::move(in), std::move(outs) };
            }
        };

        template<class I, class... Os>
        using copy_classify_result = in_outs_result<I, Os...>;

        namespace details
        {
            template<size_t IDX, class T, class... Args>
            struct nth_type
            {
                using type = nth_type<IDX - 1, Args...>::type;
            };

            template<class T, class... Args>
            struct nth_type<0, T, Args...>
            {
                using type = T;
            };

            template<size_t IDX, class... Args>
            using nth_type_t = nth_type<IDX, Args...>::type;

            template<class I, class... Args>
            struct copy_classify_ret
            {
                static auto helper()
                {
                    return
                        []<size_t... idx>(std::index_sequence<idx...>)
                    {
                        return (copy_classify_result<I, nth_type_t<2 * idx, Args...>...>*)nullptr;
                    }(std::make_index_sequence<sizeof...(Args) / 2 + sizeof...(Args) % 2>{});
                }

                using type = std::remove_cvref_t<decltype(*helper())>;
            };
            template<class I, class... Args>
            using copy_classify_ret_t = copy_classify_ret<I, Args...>::type;
        }

        struct copy_classify_fn
        {
            template <std::input_iterator I, std::sentinel_for<I> S, class... Args>
            constexpr details::copy_classify_ret_t<I, Args...> operator()(I first, S last, Args... args)const
            {
                auto tup = std::tie(args...);
                for (; first != last; ++first)
                {
                    auto op = [&] <size_t IDX> ()
                    {
                        if constexpr (IDX == sizeof...(args) - 1)
                        {
                            *std::get<IDX>(tup) = *first;
                            ++std::get<IDX>(tup);
                            return false;
                        }
                        else
                        {
                            if (std::invoke(std::get<IDX + 1>(tup), *first))
                            {
                                *std::get<IDX>(tup) = *first;
                                ++std::get<IDX>(tup);
                                return false;
                            }
                            else
                            {
                                return true;
                            }
                        }
                    };
                    [&] <size_t... Idx>(std::index_sequence<Idx...>)
                    {
                        (op.template operator() < 2 * Idx > () && ...);
                    }(std::make_index_sequence<sizeof...(args) / 2 + sizeof...(args) % 2>{});
                }
                return[&]<size_t... Idx>(std::index_sequence<Idx...>) -> details::copy_classify_ret_t<I, Args...>
                {
                    return details::copy_classify_ret_t<I, Args...>{std::move(first), { std::move(std::get<2 * Idx>(tup))... }};
                }(std::make_index_sequence<sizeof...(args) / 2 + sizeof...(args) % 2>{});
            }

            template <std::ranges::input_range R, class... Args>
            constexpr details::copy_classify_ret_t<std::ranges::borrowed_iterator_t<R>, Args...> operator()(R&& r, Args... args)const
            {
                auto tup = std::tie(args...);
                auto op = [&]<size_t I>() -> decltype(auto)
                {
                    if constexpr (I % 2 == 0)
                    {
                        return std::move(std::get<I>(tup));
                    }
                    else
                    {
                        return std::ref(std::get<I>(tup));
                    }
                };
                auto& rf = *this;
                return[&]<size_t... IDX>(std::index_sequence<IDX...>)
                {
                    return rf(std::ranges::begin(r), std::ranges::end(r), op.template operator() < IDX > ()...);
                }(std::make_index_sequence<sizeof...(args)>{});
            }

        };

        inline constexpr copy_classify_fn copy_classify;
    }
}