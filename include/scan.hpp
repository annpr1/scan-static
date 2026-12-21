#pragma once

#include "parse.hpp"

namespace stdx {

template <details::format_string Fmt, details::fixed_string Source, typename... Ts>
consteval auto scan() {
    static_assert((details::supported_type<Ts> && ...),
                  "scan supports only fixed-width integers and string_view (including cv, excluding references)");
    static_assert(sizeof...(Ts) == Fmt.number_placeholders, "The number of types must match the placeholders");

    if constexpr ((details::supported_type<Ts> && ...) && sizeof...(Ts) == Fmt.number_placeholders) {
        if constexpr (sizeof...(Ts) == 0) {
            constexpr std::string_view format(Fmt.fmt.data, Fmt.fmt.size() - 1);
            constexpr std::string_view source(Source.data, Source.size() - 1);
            static_assert(format == source, "Source does not match the format");
        }

        const auto make_result = []<std::size_t... Is>(std::index_sequence<Is...>) {
            using result_type = details::scan_result<Ts...>;
            return result_type{typename result_type::tuple_type{details::parse_input<Is, Fmt, Source, Ts>()...}};
        };
        return make_result(std::index_sequence_for<Ts...>{});
    }
}

}  // namespace stdx
