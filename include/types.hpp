#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace stdx::details {

template <std::size_t N>
struct fixed_string {
    char data[N]{};

    constexpr fixed_string(const char (&str)[N]) {
        for (std::size_t i = 0; i < N; ++i) {
            data[i] = str[i];
        }
    }

    template <std::size_t M>
    constexpr fixed_string(const char (&str)[M]) {
        static_assert(M <= N, "The string does not fit in fixed_string");
        for (std::size_t i = 0; i < M; ++i) {
            data[i] = str[i];
        }
    }

    constexpr fixed_string(const char *first, const char *last) {
        std::size_t i = 0;
        while (first != last && i + 1 < N) {
            data[i++] = *first++;
        }
    }

    constexpr std::size_t size() const { return N; }
};

struct parse_error : fixed_string<128> {
    using fixed_string<128>::fixed_string;
};

template <typename T>
concept signed_integer =
    std::same_as<std::remove_cv_t<T>, std::int8_t> || std::same_as<std::remove_cv_t<T>, std::int16_t> ||
    std::same_as<std::remove_cv_t<T>, std::int32_t> || std::same_as<std::remove_cv_t<T>, std::int64_t>;

template <typename T>
concept unsigned_integer =
    std::same_as<std::remove_cv_t<T>, std::uint8_t> || std::same_as<std::remove_cv_t<T>, std::uint16_t> ||
    std::same_as<std::remove_cv_t<T>, std::uint32_t> || std::same_as<std::remove_cv_t<T>, std::uint64_t>;

template <typename T>
concept integer_type = signed_integer<T> || unsigned_integer<T>;

template <typename T>
concept string_type = std::same_as<std::remove_cv_t<T>, std::string_view>;

template <typename T>
concept supported_type = integer_type<T> || string_type<T>;

template <typename... Ts>
class scan_result {
public:
    using tuple_type = std::tuple<std::remove_cv_t<Ts>...>;

    constexpr explicit scan_result(tuple_type values) : values_(std::move(values)) {}

    constexpr const tuple_type &values() const & { return values_; }

    constexpr tuple_type &values() & { return values_; }

    constexpr tuple_type values() && { return std::move(values_); }

private:
    tuple_type values_;
};

}  // namespace stdx::details
