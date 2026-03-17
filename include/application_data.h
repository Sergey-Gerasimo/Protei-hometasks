#ifndef APPLICATION_DATA_H
#define APPLICATION_DATA_H
#pragma once

#include <array>
#include <cstddef>
#include <iostream>
#include <string>
#include <variant>

enum class VectorType { CHAR, INT, FLOAT, UNDEFINED };

using CharArray = std::array<char, 4>;
using IntArray = std::array<int, 4>;
using FloatArray = std::array<float, 4>;

class ApplicationData {
public:
  ApplicationData();

  void set_pseudo(const std::string &pseudo);
  std::string get_pseudo() const;

  void set_type(VectorType type);
  VectorType get_type() const;

  void set_vector(char a, char b, char c, char d);
  void set_vector(int a, int b, int c, int d);
  void set_vector(float a, float b, float c, float d);

  std::array<float, 4> to_float_array() const;

  void set_vector_from_float(const std::array<float, 4> &farr);

  void print_vector(std::ostream &os);

private:
  std::string _pseudo;
  VectorType _type = VectorType::UNDEFINED;
  std::variant<std::monostate, CharArray, IntArray, FloatArray> _vector;
};

std::ostream &operator<<(std::ostream &os, ApplicationData app_data);
std::ostream &operator<<(std::ostream &os, VectorType type);
VectorType map_type(const std::string &type);

inline const std::unordered_map<std::string, VectorType> TYPE_MAP = {
    {"CHAR", VectorType::CHAR},
    {"INT", VectorType::INT},
    {"FLOAT", VectorType::FLOAT}};

#endif
