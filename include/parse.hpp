#pragma once

#include <expected>
#include <limits>

#include "format_string.hpp"
#include "types.hpp"

namespace stdx::details {

template <std::size_t I, format_string Fmt, fixed_string Source>
consteval auto get_current_source_for_parsing() {
    static_assert(I < Fmt.number_placeholders, "Invalid placeholder index");
    constexpr std::string_view format(Fmt.fmt.data, Fmt.fmt.size() - 1);
    constexpr std::string_view source(Source.data, Source.size() - 1);
    constexpr auto positions = Fmt.placeholder_positions;
    constexpr auto start = positions[I].first;
    constexpr auto end = positions[I].second;

    constexpr auto source_start = [&] {
        if constexpr (I == 0) {
            constexpr auto prefix = format.substr(0, start);
            static_assert(source.starts_with(prefix), "Source does not match the format prefix");
            return start;
        } else {
            constexpr auto previous = get_current_source_for_parsing<I - 1, Fmt, Source>();
            constexpr auto separator_size = start - positions[I - 1].second - 1;
            return previous.second + separator_size;
        }
    }();

    constexpr auto source_end = [&] {
        if constexpr (I + 1 == Fmt.number_placeholders) {
            constexpr auto suffix = format.substr(end + 1);
            static_assert(source.ends_with(suffix), "Source does not match the format suffix");
            static_assert(source.size() >= suffix.size(), "Source is too short");
            return source.size() - suffix.size();
        } else {
            constexpr auto separator = format.substr(end + 1, positions[I + 1].first - end - 1);
            static_assert(!separator.empty(), "Placeholders must be separated by literal text");
            constexpr auto pos = source.find(separator, source_start);
            static_assert(pos != std::string_view::npos, "Separator was not found in source");
            return pos;
        }
    }();

    static_assert(source_start <= source_end && source_end <= source.size(), "Invalid source boundaries");
    return std::pair{source_start, source_end};
}

template <integer_type T, fixed_string Text>
consteval std::expected<std::remove_cv_t<T>, parse_error> parse_value() {
    using value_type = std::remove_cv_t<T>;
    constexpr std::string_view text(Text.data, Text.size() - 1);
    if (text.empty()) {
        return std::unexpected(parse_error{"Empty number"});
    }

    std::size_t pos = 0;
    const bool negative = text[0] == '-';
    if (text[0] == '+' || negative) {
        ++pos;
    }
    if (pos == text.size()) {
        return std::unexpected(parse_error{"A sign must be followed by digits"});
    }
    if (negative && unsigned_integer<T>) {
        return std::unexpected(parse_error{"Unsigned number cannot have a minus sign"});
    }

    std::uint64_t limit = std::numeric_limits<value_type>::max();
    if constexpr (signed_integer<T>) {
        if (negative) {
            ++limit;
        }
    }

    std::uint64_t value = 0;
    for (; pos < text.size(); ++pos) {
        if (text[pos] < '0' || text[pos] > '9') {
            return std::unexpected(parse_error{"Invalid digit"});
        }
        const auto digit = static_cast<std::uint64_t>(text[pos] - '0');
        if (value > (limit - digit) / 10) {
            return std::unexpected(parse_error{"Number is out of range"});
        }
        value = value * 10 + digit;
    }

    if constexpr (signed_integer<T>) {
        if (negative && value != 0) {
            return static_cast<value_type>(-static_cast<value_type>(value - 1) - 1);
        }
    }
    return static_cast<value_type>(value);
}

template <string_type T, fixed_string Text>
consteval std::expected<std::string_view, parse_error> parse_value() {
    return std::string_view(Text.data, Text.size() - 1);
}

template <std::size_t I, format_string Fmt, fixed_string Source, supported_type T>
consteval auto parse_input() {
    constexpr auto bounds = get_current_source_for_parsing<I, Fmt, Source>();
    constexpr fixed_string<bounds.second - bounds.first + 1> text(Source.data + bounds.first,
                                                                  Source.data + bounds.second);
    constexpr auto position = Fmt.placeholder_positions[I];
    constexpr char specifier = position.second - position.first == 1 ? '\0' : Fmt.fmt.data[position.first + 2];
    static_assert(specifier == '\0' || (specifier == 'd' && signed_integer<T>) ||
                      (specifier == 'u' && unsigned_integer<T>) || (specifier == 's' && string_type<T>),
                  "Specifier does not match the requested type");

    constexpr auto result = parse_value<T, text>();
    static_assert(result.has_value(), "Cannot parse value: check digits, sign and type range");
    if constexpr (result.has_value()) {
        return *result;
    } else {
        return std::remove_cv_t<T>{};
    }
}

}  // namespace stdx::details
