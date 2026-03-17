#include "application_data.h"
#include <gtest/gtest.h>
#include <sstream>

// Тест конструктора по умолчанию
TEST(ApplicationDataTest, DefaultConstructor) {
  ApplicationData data;
  EXPECT_EQ(data.get_pseudo(), "Unknown");
  EXPECT_EQ(data.get_type(), VectorType::UNDEFINED);

  std::ostringstream oss;
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "null");
}

// Тест установки и получения псевдонима
TEST(ApplicationDataTest, SetGetPseudo) {
  ApplicationData data;
  data.set_pseudo("TestUser");
  EXPECT_EQ(data.get_pseudo(), "TestUser");
}

// Тест исключения при пустом псевдониме
TEST(ApplicationDataTest, SetPseudoEmptyThrows) {
  ApplicationData data;
  EXPECT_THROW(data.set_pseudo(""), std::invalid_argument);
}

// Тест установки типа и состояния вектора
TEST(ApplicationDataTest, SetType) {
  ApplicationData data;

  data.set_type(VectorType::CHAR);
  EXPECT_EQ(data.get_type(), VectorType::CHAR);
  // Вектор должен быть пустым (значения не определены, но печать не падает)
  std::ostringstream oss;
  data.print_vector(oss);
  // Для пустого массива печатаются скобки с мусором, но мы не проверяем
  // конкретные значения, просто убеждаемся, что вывод содержит открывающую
  // скобку и закрывающую (нет "null")
  EXPECT_TRUE(oss.str().find('(') != std::string::npos);
  EXPECT_TRUE(oss.str().find(')') != std::string::npos);

  data.set_type(VectorType::INT);
  EXPECT_EQ(data.get_type(), VectorType::INT);

  data.set_type(VectorType::FLOAT);
  EXPECT_EQ(data.get_type(), VectorType::FLOAT);

  data.set_type(VectorType::UNDEFINED);
  EXPECT_EQ(data.get_type(), VectorType::UNDEFINED);
  oss.str(""); // очищаем
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "null");
}

// Тест установки значений вектора для типа CHAR
TEST(ApplicationDataTest, SetVectorChar) {
  ApplicationData data;
  data.set_type(VectorType::CHAR);
  data.set_vector('a', 'b', 'c', 'd');

  std::ostringstream oss;
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "(a, b, c, d)");
}

// Тест установки значений вектора для типа INT
TEST(ApplicationDataTest, SetVectorInt) {
  ApplicationData data;
  data.set_type(VectorType::INT);
  data.set_vector(10, 20, 30, 40);

  std::ostringstream oss;
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "(10, 20, 30, 40)");
}

// Тест установки значений вектора для типа FLOAT
TEST(ApplicationDataTest, SetVectorFloat) {
  ApplicationData data;
  data.set_type(VectorType::FLOAT);
  data.set_vector(1.5f, 2.5f, 3.5f, 4.5f);

  std::ostringstream oss;
  data.print_vector(oss);
  // Обратите внимание: float может выводиться с разной точностью, но обычно
  // достаточно
  EXPECT_EQ(oss.str(), "(1.5, 2.5, 3.5, 4.5)");
}

// Тест исключения при попытке установить вектор несоответствующего типа
TEST(ApplicationDataTest, SetVectorWrongTypeThrows) {
  ApplicationData data;
  data.set_type(VectorType::CHAR);

  // Пытаемся установить int-вектор при типе CHAR
  EXPECT_THROW(data.set_vector(1, 2, 3, 4), std::logic_error);

  data.set_type(VectorType::INT);
  EXPECT_THROW(data.set_vector('a', 'b', 'c', 'd'), std::logic_error);
}

// Тест оператора вывода для VectorType
TEST(ApplicationDataTest, VectorTypeOutput) {
  std::ostringstream oss;
  oss << VectorType::CHAR;
  EXPECT_EQ(oss.str(), "char");
  oss.str("");
  oss << VectorType::INT;
  EXPECT_EQ(oss.str(), "int");
  oss.str("");
  oss << VectorType::FLOAT;
  EXPECT_EQ(oss.str(), "float");
  oss.str("");
  oss << VectorType::UNDEFINED;
  EXPECT_EQ(oss.str(), "undefined");
}

// Тест оператора вывода для ApplicationData
TEST(ApplicationDataTest, ApplicationDataOutput) {
  ApplicationData data;
  data.set_pseudo("Test");
  data.set_type(VectorType::INT);
  data.set_vector(5, 6, 7, 8);

  std::ostringstream oss;
  oss << data;

  std::string expected = "Параметры приложения: \n"
                         "\tПрведоним: Test\n"
                         "\tТип вектора: int\n"
                         "\tВектор: (5, 6, 7, 8)\n";

  EXPECT_EQ(oss.str(), expected);
}

// Тест печати вектора для разных типов
TEST(ApplicationDataTest, PrintVector) {
  ApplicationData data;

  // CHAR
  data.set_type(VectorType::CHAR);
  data.set_vector('x', 'y', 'z', 'w');
  std::ostringstream oss;
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "(x, y, z, w)");

  // INT
  data.set_type(VectorType::INT);
  data.set_vector(100, 200, 300, 400);
  oss.str("");
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "(100, 200, 300, 400)");

  // FLOAT
  data.set_type(VectorType::FLOAT);
  data.set_vector(1.1f, 2.2f, 3.3f, 4.4f);
  oss.str("");
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "(1.1, 2.2, 3.3, 4.4)");

  // UNDEFINED
  data.set_type(VectorType::UNDEFINED);
  oss.str("");
  data.print_vector(oss);
  EXPECT_EQ(oss.str(), "null");
}
