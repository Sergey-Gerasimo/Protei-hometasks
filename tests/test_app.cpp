#include "app.h"
#include "config.h"
#include <gtest/gtest.h>
#include <sstream>

// Вспомогательная функция для запуска приложения с заданным вводом и получения
// вывода
std::string runWithInput(const std::string &input,
                         const Config &config = Config()) {
  std::stringstream input_stream(input);
  std::stringstream output_stream;

  auto old_cin = std::cin.rdbuf(input_stream.rdbuf());
  auto old_cout = std::cout.rdbuf(output_stream.rdbuf());

  Application app(config);
  app.run();

  std::cin.rdbuf(old_cin);
  std::cout.rdbuf(old_cout);

  return output_stream.str();
}

// Тест: команда exit
TEST(ApplicationTest, ExitCommand) {
  std::string input = "exit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Прощай, дорогой друг!"), std::string::npos);
}

// Тест: команда help
TEST(ApplicationTest, HelpCommand) {
  std::string input = "help\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Скорая помощь!"), std::string::npos);
  EXPECT_NE(output.find("set_pseudo"), std::string::npos);
}

// Тест: установка псевдонима (успех)
TEST(ApplicationTest, SetPseudoSuccess) {
  std::string input = "set_pseudo TestUser\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Псевдоним TestUser успешно установлен"),
            std::string::npos);
}

// Тест: установка пустого псевдонима (должна быть ошибка)
TEST(ApplicationTest, SetPseudoEmpty) {
  std::string input = "set_pseudo \nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Ошибка: Псевдоним не может быть пустым!"),
            std::string::npos);
}

// Тест: установка типа вектора INT (успех)
TEST(ApplicationTest, SetTypeIntSuccess) {
  std::string input = "set_type INT\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Тип вектора успешно установлен: int"),
            std::string::npos);
}

// Тест: установка неверного типа вектора
TEST(ApplicationTest, SetTypeInvalid) {
  std::string input = "set_type UNKNOWN\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Ошибка: Неизвестный тип вектора: UNKNOWN"),
            std::string::npos);
}

// Тест: попытка установить вектор до указания типа
TEST(ApplicationTest, SetVectorBeforeType) {
  std::string input = "set_vector 1 2 3 4\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Ошибка: Нельзя ввести вектор до указания его типа"),
            std::string::npos);
}

// Тест: установка вектора после указания типа INT
TEST(ApplicationTest, SetVectorAfterType) {
  std::string input = "set_type INT\nset_vector 10 20 30 40\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Векто успешно установлен: (10, 20, 30, 40)"),
            std::string::npos);
}

// Тест: установка вектора после типа CHAR
TEST(ApplicationTest, SetVectorChar) {
  std::string input = "set_type CHAR\nset_vector a b c d\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Векто успешно установлен: (a, b, c, d)"),
            std::string::npos);
}

// Тест: установка вектора после типа FLOAT
TEST(ApplicationTest, SetVectorFloat) {
  std::string input = "set_type FLOAT\nset_vector 1.5 2.5 3.5 4.5\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Векто успешно установлен: (1.5, 2.5, 3.5, 4.5)"),
            std::string::npos);
}

// Тест: команда show после установки данных
TEST(ApplicationTest, ShowCommand) {
  std::string input =
      "set_pseudo Test\nset_type INT\nset_vector 1 2 3 4\nshow\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Псевдоним: Test"), std::string::npos);
  EXPECT_NE(output.find("Тип вектора: int"), std::string::npos);
  EXPECT_NE(output.find("Вектор: (1, 2, 3, 4)"), std::string::npos);
}

// Тест: неизвестная команда игнорируется
TEST(ApplicationTest, UnknownCommand) {
  std::string input = "blabla\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_EQ(output.find("Ошибка"), std::string::npos);
}

// Тест: регистронезависимость команд
TEST(ApplicationTest, CaseInsensitiveCommands) {
  std::string input = "SET_PSEUDO CaseTest\nSeT_tYpE INT\nShOw\nexit\n";
  std::string output = runWithInput(input);
  EXPECT_NE(output.find("Псевдоним CaseTest успешно установлен"),
            std::string::npos);
  EXPECT_NE(output.find("Тип вектора успешно установлен: int"),
            std::string::npos);
  EXPECT_NE(output.find("Псевдоним: CaseTest"), std::string::npos);
}
