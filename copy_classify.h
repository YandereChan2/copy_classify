#pragma once
#include <utility>
#include <tuple>
#include <ranges>
#include <iterator>
#include <concepts>
#include <functional>
#include <type_traits>

#include "copy_classify/arg_requires.h"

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
            template<class... Args>
            using classify_outs_seq = std::make_index_sequence<(sizeof...(Args) + 1) / 2>;

            template<class I, class... Args>
            struct copy_classify_ret
            {
                template<size_t... Idx>
                static auto helper(std::index_sequence<Idx...>)
                    -> copy_classify_result<I, std::tuple_element_t<2 * Idx, std::tuple<Args...>>...>;

                using type = decltype(helper(classify_outs_seq<Args...>{}));
            };
            template<class I, class... Args>
            using copy_classify_ret_t = copy_classify_ret<I, Args...>::type;
        }

        struct copy_classify_fn
        {
            template <std::input_iterator I, std::sentinel_for<I> S, class... Args>
                requires details::copy_classify_args<I, Args...>
            constexpr details::copy_classify_ret_t<I, Args...> operator()(I first, S last, Args... args)const
            {
                auto tup = std::tie(args...);
                auto copy_to = [&](auto& out)
                {
                    *out = *first;
                    ++out;
                    return true;
                };
                auto try_out = [&]<size_t IDX>()
                {
                    if constexpr (IDX + 1 == sizeof...(Args))
                    {
                        return copy_to(std::get<IDX>(tup));
                    }
                    else
                    {
                        return std::invoke(std::get<IDX + 1>(tup), *first) && copy_to(std::get<IDX>(tup));
                    }
                };
                for (; first != last; ++first)
                {
                    [&]<size_t... Idx>(std::index_sequence<Idx...>)
                    {
                        (try_out.template operator()<2 * Idx>() || ...);
                    }(details::classify_outs_seq<Args...>{});
                }
                return [&]<size_t... Idx>(std::index_sequence<Idx...>) -> details::copy_classify_ret_t<I, Args...>
                {
                    return { std::move(first), { std::move(std::get<2 * Idx>(tup))... } };
                }(details::classify_outs_seq<Args...>{});
            }

            template <std::ranges::input_range R, class... Args>
                requires details::copy_classify_args<std::ranges::iterator_t<R>, Args...>
            constexpr details::copy_classify_ret_t<std::ranges::borrowed_iterator_t<R>, Args...> operator()(R&& r, Args... args)const
            {
                return (*this)(std::ranges::begin(r), std::ranges::end(r), std::move(args)...);
            }
        };

        inline constexpr copy_classify_fn copy_classify;
    }
}
