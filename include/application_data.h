#pragma once

#include <array>
#include <iostream>
#include <string>

enum class VectorType { CHAR, INT, FLOAT, UNDEFINED };

class ApplicationData {
public:
  ApplicationData() = default;

  void set_pseudo(const std::string &pseudo);
  std::string get_pseudo() const;

  void set_type(VectorType type);
  VectorType get_type() const;

  template <typename T> void set_vector(const std::array<T, 4> &arr);

  void set_vector(char a, char b, char c, char d) {
    set_vector(std::array<char, 4>{a, b, c, d});
  }
  void set_vector(int a, int b, int c, int d) {
    set_vector(std::array<int, 4>{a, b, c, d});
  }
  void set_vector(float a, float b, float c, float d) {
    set_vector(std::array<float, 4>{a, b, c, d});
  }

  std::array<float, 4> to_float_array() const { return _vector; }

  void print_vector(std::ostream &os) const;

private:
  std::string _pseudo;
  VectorType _type = VectorType::UNDEFINED;
  std::array<float, 4> _vector{};
};

template <typename T>
void ApplicationData::set_vector(const std::array<T, 4> &arr) {
  for (size_t i = 0; i < 4; ++i) {
    _vector[i] = static_cast<float>(arr[i]);
  }

  if constexpr (std::is_same_v<T, char>)
    _type = VectorType::CHAR;
  else if constexpr (std::is_same_v<T, int>)
    _type = VectorType::INT;
  else if constexpr (std::is_same_v<T, float>)
    _type = VectorType::FLOAT;
  else
    _type = VectorType::UNDEFINED;
}
