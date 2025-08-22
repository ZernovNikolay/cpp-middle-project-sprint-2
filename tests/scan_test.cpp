#include <gtest/gtest.h>

#include "scan.hpp"
#include "types.hpp"

using namespace std::literals;

// Вспомогательная функция для проверки успешного результата
template<typename... Ts>
void expect_scan_success(std::string_view input, std::string_view format, 
                        const std::tuple<Ts...>& expected) {
    auto result = stdx::scan<Ts...>(input, format);
    ASSERT_TRUE(result.has_value()) << "Scan failed: " << result.error().message;
    EXPECT_EQ(result.value().scan_values, expected);
}

// Вспомогательная функция для проверки ошибки
template<typename... Ts>
void expect_scan_error(std::string_view input, std::string_view format, 
                      std::string_view expected_error_substring) {
    auto result = stdx::scan<Ts...>(input, format);
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().message.find(expected_error_substring), std::string::npos)
        << "Expected error containing: '" << expected_error_substring 
        << "', but got: '" << result.error().message << "'";
}

// тестирование целочисленных типов
TEST(ScanTest, BasicIntegerParsing) {

    // положительный int
    expect_scan_success("Number: 42", "Number: {}", 
                       std::make_tuple(42));
    
    // отрицательный int
    expect_scan_success("Value: -123", "Value: {}", 
                       std::make_tuple(-123));
    
    // различные int
    expect_scan_success("Numbers: 10 20 30", "Numbers: {} {} {}", 
                       std::make_tuple(int8_t{10}, int16_t{20}, int32_t{30}));
}

// тестирование unsigned целочисленных типов
TEST(ScanTest, UnsignedIntegerParsing) {
    expect_scan_success("Count: 255", "Count: {}", 
                       std::make_tuple(uint8_t{255}));
    
    expect_scan_success("ID: 4294967295", "ID: {}", 
                       std::make_tuple(uint32_t{4294967295}));
    
    // Ошибка при отрицательном числе для unsigned
    expect_scan_error<uint32_t>("ID: -1", "ID: {}", stdx::details::error::INVALID_NUMBER);
}

// тестирование чисел с плавающей точкой
TEST(ScanTest, FloatParsing) {
    expect_scan_success("Pi: 3.14159", "Pi: {}", 
                       std::make_tuple(3.14159f));
    
    expect_scan_success("Values: 1.5 2.75", "Values: {} {}", 
                       std::make_tuple(float{1.5f}, double{2.75}));
    
    // Научная нотация
    expect_scan_success("Scientific: 1.23e-4", "Scientific: {}", 
                       std::make_tuple(1.23e-4));
}

// тестирование строк
TEST(ScanTest, StringParsing) {
    expect_scan_success("Hello world", "{} world", 
                       std::make_tuple("Hello"sv));
    
    expect_scan_success("Name: John", "Name: {}", 
                       std::make_tuple(std::string{"John"}));
    
    // Пустая строка
    expect_scan_success("Empty: ", "Empty: {}", 
                       std::make_tuple(""sv));
}

// тестирование смешанных типов
TEST(ScanTest, MixedTypesParsing) {
    expect_scan_success("User: John Age: 25 Score: 95.5", 
                       "User: {} Age: {} Score: {}", 
                       std::make_tuple("John"sv, 25, 95.5f));
    
    expect_scan_success("Data: 42 test 3.14", "Data: {} {} {}", 
                       std::make_tuple(uint16_t{42}, "test"s, 3.14));
}

// тестирование корректных спецификаторов
TEST(ScanTest, ExplicitConversionSpecifiers) {

    expect_scan_success("Number: 42", "Number: {%d}", 
                       std::make_tuple(42));
    
    expect_scan_success("Text: hello", "Text: {%s}", 
                       std::make_tuple("hello"sv));
    
    expect_scan_success("Unsigned: 100", "Unsigned: {%u}", 
                       std::make_tuple(uint32_t{100}));
    
    expect_scan_success("Float: 3.14", "Float: {%f}", 
                       std::make_tuple(3.14f));
}

// тестирование некорректных спецификаторов
TEST(ScanTest, InvalidConversionSpecifiers) {

    expect_scan_error<int>("Number: 42", "Number: {%u}", 
                       stdx::details::error::WRONG_SPECIFIER);
    
    expect_scan_error<std::string>("Text: hello", "Text: {%v}", 
                       stdx::details::error::WRONG_SPECIFIER);
    
    expect_scan_error<size_t>("Unsigned: 100", "Unsigned: {%d}", 
                       stdx::details::error::WRONG_SPECIFIER);
    
    expect_scan_error<float>("Float: 3.14", "Float: {%l}", 
                       stdx::details::error::WRONG_SPECIFIER);
}

// тестирование CV-типов
TEST(ScanTest, CVQualifiedTypes) {

    const int int_ = 100;
    const std::string_view str_ = "hello";
    volatile int int_v = 42;

    expect_scan_success("Value: 100", "Value: {}", 
                       std::make_tuple(int_));
    
    expect_scan_success("Text: hello", "Text: {}", 
                       std::make_tuple(str_));
    
    expect_scan_success("Number: 42", "Number: {}", 
                       std::make_tuple(int_v));
}

// различные ошибки
TEST(ScanTest, ErrorConditions) {
    // Несоответствие формата
    expect_scan_error<int>("Hello", "Goodbye {}", 
        stdx::details::error::INVALID_FORMATTING_STRING);
    
    // Неправильный тип числа
    expect_scan_error<int>("Number: abc", "Number: {}", 
        stdx::details::error::INVALID_NUMBER);
    
    // Недостаточно аргументов
    expect_scan_error<int, int>("Only one: 1", "Only one: {}", 
        stdx::details::error::INVALID_NUMBER_ARGUMENTS);
    
    // Слишком много аргументов
    expect_scan_error<int>("Two: 1, 2", "Two: {} {}", 
        stdx::details::error::INVALID_NUMBER_ARGUMENTS);
    
    // Выход за границы типа
    expect_scan_error<int8_t>("Value: 1000", "Value: {}", 
        stdx::details::error::OVERFLOW_NUMBER);
}

// граничные случаи для целых чисел
TEST(ScanTest, EdgeCasesInt) {

    expect_scan_success("Min: -128", "Min: {}", 
                       std::make_tuple(int8_t{-128}));
    
    expect_scan_success("Max: 127", "Max: {}", 
                       std::make_tuple(int8_t{127}));
    
    expect_scan_success("Umax: 255", "Umax: {}", 
                       std::make_tuple(uint8_t{255}));

    expect_scan_success("Big: 9223372036854775807", "Big: {}", 
                       std::make_tuple(INT64_MAX));
    
    expect_scan_success("UBig: 18446744073709551615", "UBig: {}", 
                       std::make_tuple(UINT64_MAX));
                       
}

// граничные случаи для дробных чисел
TEST(ScanTest, EdgeCasesFloat) {

    expect_scan_success("Zero: 0", "Zero: {}", 
        std::make_tuple(0));
    
    expect_scan_success("Float zero: 0.0", "Float zero: {}", 
        std::make_tuple(0.0f));

    expect_scan_success("Double: 1.7976931348623157e+308", "Double: {}", 
        std::make_tuple(1.7976931348623157e+308));
                       
}

// проверка пробельных символов
TEST(ScanTest, WhitespaceHandling) {

    expect_scan_success("  Value: 42 ", "Value: {} ", 
                       std::make_tuple(42));
    
    expect_scan_success("Text:\thello\tworld", "Text:\t{}\tworld", 
                       std::make_tuple("hello"sv));
    
    expect_scan_success("Multi\nline\ntext", "Multi\n{}\ntext", 
                       std::make_tuple("line"sv));
}

// проверка строк с пробелами и специальными символами
TEST(ScanTest, SpecialStringCases) {

    expect_scan_success("Name: John Doe", "Name: {}", 
                       std::make_tuple("John Doe"sv));

    expect_scan_success("Path: /home/user/file.txt", "Path: {}", 
                       std::make_tuple("/home/user/file.txt"sv));
    
    expect_scan_success("Email: test@example.com", "Email: {}", 
                       std::make_tuple("test@example.com"sv));
}

// скобки в input строке
TEST(ScanTest, FormatStringVariations) {

    expect_scan_success("Test {} value", "Test {} value", 
                       std::make_tuple("{}"sv));
    
    expect_scan_success("Mixed {}{}specifiers", "Mixed {}{}specifiers", 
                       std::make_tuple("{}{}"s, ""s));
    
}

TEST(ScanTest, TypeCompatibility) {
    // Проверка совместимости типов
    expect_scan_success("Value: 100", "Value: {}", 
                       std::make_tuple(int32_t{100}));
    
    // Должно работать с меньшими типами
    expect_scan_success("Small: 50", "Small: {}", 
                       std::make_tuple(int8_t{50}));
}

// пустой ввод
TEST(ScanTest, EmptyInput) {
    // Пустой ввод
    expect_scan_error<int>("", "{}", stdx::details::error::INVALID_NUMBER);
    
    expect_scan_success("", "", std::make_tuple());
    
    // Пустая строка с плейсхолдером
    expect_scan_success(" ", " {}", std::make_tuple(""sv));
}