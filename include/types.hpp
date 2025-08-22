#pragma once
#include <string>
#include <tuple>

namespace stdx::details {

// Класс для хранения ошибки неуспешного сканирования

struct scan_error {
    std::string message;
};

// Шаблонный класс для хранения результатов успешного сканирования

template <typename... Ts>
struct scan_result {
    // здесь ваш код

    std::tuple<Ts...> scan_values;

    template <typename T>
    T values(size_t i){
        return std::get<i>(scan_values);
    }


};

namespace specifier {

const std::string string_ = "%s";
const std::string integer_ = "%d";
const std::string natural_ = "%u";
const std::string floating_ = "%f";

}

namespace error {

const std::string CLEAR = "";

const std::string INVALID_NUMBER_ARGUMENTS = "The number of specified parameters does not match the parameters in the formatting string.";

const std::string INVALID_NUMBER = " is not a number belonging to the specified type.";

const std::string OVERFLOW_NUMBER = " is larger than an type.";

const std::string WRONG_SPECIFIER = "is wrong conversion-specifier.";

const std::string CORRECT_SPECIFIER_STRING = "For string types you should use " + specifier::string_;

const std::string CORRECT_SPECIFIER_INTEGER = "For integers types you should use " + specifier::integer_;

const std::string CORRECT_SPECIFIER_NATURAL = "For natural numbers types you should use " + specifier::natural_;

const std::string CORRECT_SPECIFIER_FLOATING = "For floating point numbers you should use " + specifier::floating_;

const std::string UNKNOWN_TYPE = "A type was found that does not belong to any of the valid variants. Contact the library developer at ...";

const std::string INVALID_FORMATTING_STRING = "Unformatted text in input and format string are different";
}

} // namespace stdx::details
