#pragma once

#include <array>
#include <expected>

#include "types.hpp"

namespace stdx::details {

template <fixed_string Str>
class format_string {
public:
    static constexpr auto fmt = Str;

    static consteval std::expected<std::size_t, parse_error> get_number_placeholders() {
        const std::string_view text(Str.data, Str.size() - 1);
        std::size_t count = 0;
        std::size_t pos = 0;

        while (pos < text.size()) {
            if (text[pos] == '}') {
                return std::unexpected(parse_error{"Unexpected closing brace"});
            }
            if (text[pos] != '{') {
                ++pos;
                continue;
            }

            ++pos;
            if (pos == text.size()) {
                return std::unexpected(parse_error{"Unclosed placeholder"});
            }
            if (text[pos] == '%') {
                ++pos;
                if (pos == text.size() || (text[pos] != 'd' && text[pos] != 'u' && text[pos] != 's')) {
                    return std::unexpected(parse_error{"Invalid specifier: use d, u or s"});
                }
                ++pos;
            }
            if (pos == text.size() || text[pos] != '}') {
                return std::unexpected(parse_error{"Expected closing brace"});
            }
            ++count;
            ++pos;
        }
        return count;
    }

private:
    static constexpr auto count_result = get_number_placeholders();
    static_assert(count_result.has_value(), "Invalid format: use {} or {%d}, {%u}, {%s}; check braces");

public:
    static constexpr std::size_t number_placeholders = count_result ? *count_result : 0;

    template <std::size_t N = number_placeholders>
    static consteval auto get_placeholder_positions() {
        static_assert(N == number_placeholders, "Incorrect number of placeholders");
        std::array<std::pair<std::size_t, std::size_t>, N> positions{};
        std::size_t index = 0;
        for (std::size_t pos = 0; pos + 1 < Str.size(); ++pos) {
            if (Str.data[pos] == '{') {
                const auto start = pos;
                while (Str.data[pos] != '}') {
                    ++pos;
                }
                positions[index++] = {start, pos};
            }
        }
        return positions;
    }

    static constexpr auto placeholder_positions = get_placeholder_positions();
};

template <fixed_string Str>
consteval auto operator""_fs() {
    return format_string<Str>{};
}

}  // namespace stdx::details
