#pragma once

#include <charconv>
#include <concepts>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

// использование traits, чтобы исключить ссылки

template<typename T>
concept Integer = std::is_integral_v<T>;

template<typename T>
concept Natural = std::is_integral_v<T> && std::is_unsigned_v<T>;

template<typename T>
concept FloatingPoint = std::is_floating_point_v<T>;

template<typename T>
concept NumberType = FloatingPoint<T> || Integer<T>;

template<typename T>
concept StringType = requires(T t) {
    requires std::constructible_from<std::string, T>;
};

template<typename T>
concept ValidType = Integer<T> || FloatingPoint<T> || StringType<T>;


template <NumberType T>
std::expected<T, scan_error> parse_value(std::string_view input) {

    T value{};
    auto [ptr, ec] = std::from_chars(input.begin(), input.end(), value);

    if (ec == std::errc::invalid_argument)
        return std::unexpected(scan_error(std::format("{}{}", input, error::INVALID_NUMBER)));
    else if (ec == std::errc::result_out_of_range)
        return std::unexpected(scan_error(std::format("{}{}", input, error::OVERFLOW_NUMBER)));

    return value;

}


template <StringType T>
std::expected<T, scan_error> parse_value(std::string_view input) {
    return T(input);
}


// Функция для парсинга значения с учетом спецификатора формата
template <ValidType T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    // здесь ваш код

    if (fmt.empty()){
        return parse_value<T>(input);
    }

    if constexpr (Natural<T>){
        if(fmt != specifier::natural_)
            return std::unexpected(details::scan_error{std::format("{}{}{}", fmt, error::WRONG_SPECIFIER, error::CORRECT_SPECIFIER_NATURAL)});
        return parse_value<T>(input);
    }

    if constexpr (Integer<T>){
        if(fmt != specifier::integer_)
            return std::unexpected(details::scan_error{std::format("{}{}{}", fmt, error::WRONG_SPECIFIER, error::CORRECT_SPECIFIER_INTEGER)});
        return parse_value<T>(input);
    }

    if constexpr (FloatingPoint<T>){
        if(fmt != specifier::floating_) return std::unexpected(details::scan_error{std::format("{}{}{}", fmt, error::WRONG_SPECIFIER, error::CORRECT_SPECIFIER_FLOATING)});
        return parse_value<T>(input);
    }

    if constexpr (StringType<T>){
        if(fmt != specifier::string_) return std::unexpected(details::scan_error{std::format("{}{}{}", fmt, error::WRONG_SPECIFIER, error::CORRECT_SPECIFIER_STRING)});
        return parse_value<T>(input);
    }

    return std::unexpected(details::scan_error{error::UNKNOWN_TYPE});

}

template<size_t I = 0, ValidType... Ts>
scan_error parse_part(std::vector<std::string_view>& input, std::vector<std::string_view>& format, std::tuple<Ts...>& result) {

    if constexpr (I < sizeof...(Ts)){

    auto out_values = parse_value_with_format<std::tuple_element_t<I, std::tuple<Ts...>>>(input[I], format[I]);

    if(out_values.has_value()){
        std::get<I>(result) = out_values.value();
        return parse_part<I+1, Ts...>(input, format, result);
    }

    return out_values.error();

    }

    return scan_error(error::CLEAR);
}

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <ValidType... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

} // namespace stdx::details