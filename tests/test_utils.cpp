#include "utils.h"
#include <gtest/gtest.h>

// Тесты для to_lower
TEST(UtilsTest, ToLowerEmptyString) {
  std::string input = "";
  std::string expected = "";
  EXPECT_EQ(to_lower(input), expected);
}

TEST(UtilsTest, ToLowerAllUpperCase) {
  std::string input = "HELLO WORLD";
  std::string expected = "hello world";
  EXPECT_EQ(to_lower(input), expected);
}

TEST(UtilsTest, ToLowerMixedCase) {
  std::string input = "HeLlO WoRlD";
  std::string expected = "hello world";
  EXPECT_EQ(to_lower(input), expected);
}

TEST(UtilsTest, ToLowerWithDigitsAndSymbols) {
  std::string input = "Hello123!@#";
  std::string expected = "hello123!@#";
  EXPECT_EQ(to_lower(input), expected);
}

TEST(UtilsTest, ToLowerAlreadyLower) {
  std::string input = "already lower";
  std::string expected = "already lower";
  EXPECT_EQ(to_lower(input), expected);
}

// Тесты для to_upper
TEST(UtilsTest, ToUpperEmptyString) {
  std::string input = "";
  std::string expected = "";
  EXPECT_EQ(to_upper(input), expected);
}

TEST(UtilsTest, ToUpperAllLowerCase) {
  std::string input = "hello world";
  std::string expected = "HELLO WORLD";
  EXPECT_EQ(to_upper(input), expected);
}

TEST(UtilsTest, ToUpperMixedCase) {
  std::string input = "HeLlO WoRlD";
  std::string expected = "HELLO WORLD";
  EXPECT_EQ(to_upper(input), expected);
}

TEST(UtilsTest, ToUpperWithDigitsAndSymbols) {
  std::string input = "Hello123!@#";
  std::string expected = "HELLO123!@#";
  EXPECT_EQ(to_upper(input), expected);
}

TEST(UtilsTest, ToUpperAlreadyUpper) {
  std::string input = "ALREADY UPPER";
  std::string expected = "ALREADY UPPER";
  EXPECT_EQ(to_upper(input), expected);
}

// Дополнительно: проверка, что функции не изменяют исходную строку (работают с
// копией)
TEST(UtilsTest, ToLowerDoesNotModifyInput) {
  std::string input = "TEST";
  std::string copy = input;
  to_lower(input);
  EXPECT_EQ(input, copy); // исходная строка не должна измениться
}

TEST(UtilsTest, ToUpperDoesNotModifyInput) {
  std::string input = "test";
  std::string copy = input;
  to_upper(input);
  EXPECT_EQ(input, copy);
}
