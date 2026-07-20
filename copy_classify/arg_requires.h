#pragma once
#include <concepts>
#include <iterator>
#include <type_traits>

namespace Yc::ranges::details
{
    template<typename I, typename... Args>
    struct is_copy_classify_args : std::false_type
    {
    };

    template<typename I>
    struct is_copy_classify_args<I> : std::true_type
    {
    };

    template<typename I, typename Out>
    struct is_copy_classify_args<I, Out> : std::bool_constant<std::output_iterator<Out, std::iter_value_t<I>>>
    {
    };

    template<typename I, typename Out, typename Pred, typename... Rest>
    struct is_copy_classify_args<I, Out, Pred, Rest...> : std::conjunction<
        std::bool_constant<std::output_iterator<Out, std::iter_value_t<I>>>,
        std::bool_constant<std::predicate<Pred, std::iter_reference_t<I>>>,
        is_copy_classify_args<I, Rest...>
    >
    {
    };

    template<typename I, typename... Args>
    concept copy_classify_args = is_copy_classify_args<I, Args...>::value;
}
