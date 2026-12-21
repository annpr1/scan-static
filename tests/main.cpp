#include "scan.hpp"

#include <limits>
#include <string>

using namespace stdx::details;
using stdx::scan;

static_assert(std::get<0>(scan<"{}"_fs, "42", std::int32_t>().values()) == 42);
static_assert(std::get<0>(scan<"{%d}"_fs, "-128", std::int8_t>().values()) == -128);
static_assert(std::get<0>(scan<"{}"_fs, "127", std::int8_t>().values()) == 127);
static_assert(std::get<0>(scan<"{}"_fs, "-32768", std::int16_t>().values()) == -32768);
static_assert(std::get<0>(scan<"{}"_fs, "32767", std::int16_t>().values()) == 32767);
static_assert(std::get<0>(scan<"{}"_fs, "-2147483648", std::int32_t>().values()) ==
              std::numeric_limits<std::int32_t>::min());
static_assert(std::get<0>(scan<"{}"_fs, "2147483647", std::int32_t>().values()) ==
              std::numeric_limits<std::int32_t>::max());
static_assert(std::get<0>(scan<"{}"_fs, "-9223372036854775808", std::int64_t>().values()) ==
              std::numeric_limits<std::int64_t>::min());
static_assert(std::get<0>(scan<"{}"_fs, "9223372036854775807", std::int64_t>().values()) ==
              std::numeric_limits<std::int64_t>::max());
static_assert(std::get<0>(scan<"{%u}"_fs, "255", std::uint8_t>().values()) == 255);
static_assert(std::get<0>(scan<"{}"_fs, "65535", std::uint16_t>().values()) == 65535);
static_assert(std::get<0>(scan<"{}"_fs, "4294967295", std::uint32_t>().values()) ==
              std::numeric_limits<std::uint32_t>::max());
static_assert(std::get<0>(scan<"{}"_fs, "18446744073709551615", std::uint64_t>().values()) ==
              std::numeric_limits<std::uint64_t>::max());
static_assert(std::get<0>(scan<"{}"_fs, "0", std::uint64_t>().values()) == 0);
static_assert(std::get<0>(scan<"{}"_fs, "-0", std::int32_t>().values()) == 0);
static_assert(std::get<0>(scan<"{}"_fs, "+42", std::int32_t>().values()) == 42);
static_assert(std::get<0>(scan<"{}"_fs, "00042", std::uint32_t>().values()) == 42);
static_assert(std::get<0>(scan<"{%s}"_fs, "hello world", std::string_view>().values()) == "hello world");
static_assert(std::get<0>(scan<"{}"_fs, "", std::string_view>().values()).empty());
static_assert(std::get<0>(scan<"[{}]"_fs, "[]", std::string_view>().values()).empty());
static_assert(std::get<0>(scan<"[{}]"_fs, "[a]b]", std::string_view>().values()) == "a]b");
static_assert(scan<""_fs, "">().values() == std::tuple<>{});
static_assert(scan<"hello"_fs, "hello">().values() == std::tuple<>{});

constexpr auto mixed = scan<"name={%s}; age={%d}; id={%u}."_fs, "name=Ann; age=-42; id=7.", std::string_view,
                            std::int32_t, std::uint16_t>();
static_assert(mixed.values() == std::tuple{std::string_view("Ann"), -42, std::uint16_t{7}});

constexpr auto saved = scan<"{}"_fs, "saved text", std::string_view>();
static_assert(std::get<0>(saved.values()) == "saved text");

template <typename T>
consteval bool check_cv() {
    constexpr auto result = scan<"{}|{}|{}|{}"_fs, "1|1|1|1", T, const T, volatile T, const volatile T>();
    const auto &[a, b, c, d] = result.values();
    return a == b && b == c && c == d;
}
static_assert(check_cv<std::int8_t>());
static_assert(check_cv<std::int16_t>());
static_assert(check_cv<std::int32_t>());
static_assert(check_cv<std::int64_t>());
static_assert(check_cv<std::uint8_t>());
static_assert(check_cv<std::uint16_t>());
static_assert(check_cv<std::uint32_t>());
static_assert(check_cv<std::uint64_t>());
static_assert(check_cv<std::string_view>());

static_assert(!supported_type<int &>);
static_assert(!supported_type<const int &>);
static_assert(!supported_type<int &&>);
static_assert(!supported_type<bool>);
static_assert(!supported_type<char>);
static_assert(!supported_type<float>);
static_assert(!supported_type<double>);
static_assert(!supported_type<std::string>);
static_assert(!supported_type<void>);

constexpr fixed_string<8> padded("abc");
static_assert(padded.data[3] == '\0' && padded.data[7] == '\0');
static_assert(decltype("a{}b{%d}"_fs)::number_placeholders == 2);
static_assert(decltype("a{}b{%d}"_fs)::placeholder_positions[1] == std::pair<std::size_t, std::size_t>{4, 7});

int main() {}
