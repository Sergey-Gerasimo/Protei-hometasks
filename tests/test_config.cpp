#include "config.h"
#include <gtest/gtest.h>

// Тест конструктора по умолчанию
TEST(ConfigTest, DefaultConstructor) {
  Config cfg;
  EXPECT_EQ(cfg.get_address(), "127.0.0.1");
  EXPECT_EQ(cfg.get_port(), 5555);
  EXPECT_EQ(cfg.get_role(), UserRole::USER);
  EXPECT_EQ(cfg.get_index(), 0);
  EXPECT_EQ(cfg.get_lib(), "MyLib");
}

// Тест загрузки из параметров (без аргументов)
TEST(ConfigTest, LoadFromParamsNoArgs) {
  const char *argv[] = {"program"};
  Config cfg = load_from_params(1, const_cast<char **>(argv));
  EXPECT_EQ(cfg.get_address(), "127.0.0.1");
  EXPECT_EQ(cfg.get_lib(), "MyLib");
}

// Тест загрузки с указанием всех параметров
TEST(ConfigTest, LoadFromParamsAllArgs) {
  const char *argv[] = {"program", "-a", "192.168.1.1", "-p", "8080",   "-r",
                        "ADMIN",   "-i", "42",          "-L", "TestLib"};
  Config cfg = load_from_params(11, const_cast<char **>(argv));
  EXPECT_EQ(cfg.get_address(), "192.168.1.1");
  EXPECT_EQ(cfg.get_port(), 8080);
  EXPECT_EQ(cfg.get_role(), UserRole::ADMIN);
  EXPECT_EQ(cfg.get_index(), 42);
  EXPECT_EQ(cfg.get_lib(), "TestLib");
}
