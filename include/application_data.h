#ifndef APPLICATION_DATA_H
#define APPLICATION_DATA_H

#include <iostream>
#include <string>

enum VectorType {
  CHAR,
  INT,
  FLOAT,
  UNDEFINED,
};

static const std::unordered_map<std::string, VectorType> TYPE_MAP = {
    {"CHAR", VectorType::CHAR},
    {"INT", VectorType::INT},
    {"FLOAT", VectorType::FLOAT}};

VectorType map_type(const std::string type);

using CharArray = std::array<char, 4>;
using IntArray = std::array<int, 4>;
using FloatArray = std::array<float, 4>;
using VectorVariant =
    std::variant<std::monostate, CharArray, IntArray, FloatArray>;

class ApplicationData {
public:
  ApplicationData();
  void set_type(VectorType type);
  VectorType get_type();

  void set_vector(char a, char b, char c, char d);
  void set_vector(int a, int b, int c, int d);
  void set_vector(float a, float b, float c, float d);
  void print_vector(std::ostream &os);

  const VectorVariant &get_vector() const { return _vector; }

  void set_pseudo(std::string pseudo);
  std::string get_pseudo();

private:
  VectorType _type;
  std::string _pseudo;
  VectorVariant _vector;
};

std::ostream &operator<<(std::ostream &os, ApplicationData app_data);
std::ostream &operator<<(std::ostream &os, VectorType type);

#endif
