#include "application_data.h"
#include "utils.h"
#include <array>
#include <climits> // для CHAR_MIN, CHAR_MAX
#include <cmath>   // для std::round
#include <stdexcept>
#include <string>

void ApplicationData::set_pseudo(const std::string &pseudo) {
  if (pseudo.empty()) {
    throw std::invalid_argument("Псевдоним не может быть пустым!");
  }
  this->_pseudo = pseudo;
}

std::string ApplicationData::get_pseudo() const { return this->_pseudo; }

void ApplicationData::set_type(VectorType type) {
  _type = type;
  switch (type) {
  case VectorType::CHAR:
    _vector = CharArray{};
    break;
  case VectorType::INT:
    _vector = IntArray{};
    break;
  case VectorType::FLOAT:
    _vector = FloatArray{};
    break;
  default:
    _vector = std::monostate{};
    break;
  }
}

VectorType ApplicationData::get_type() const { return this->_type; }

VectorType map_type(const std::string &type) {
  std::string upperType = to_upper(type);
  auto it = TYPE_MAP.find(upperType);
  if (it == TYPE_MAP.end()) {
    throw std::invalid_argument("Неизвестный тип вектора: " + type);
  }
  return it->second;
}

ApplicationData::ApplicationData() {
  this->set_pseudo("Unknown");
  this->set_type(VectorType::UNDEFINED);
}

void ApplicationData::print_vector(std::ostream &os) {
  std::visit(
      [&os](const auto &v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, std::monostate>) {
          os << "null";
        } else {
          os << "(";
          for (size_t i = 0; i < v.size(); ++i) {
            if (i > 0)
              os << ", ";
            os << v[i];
          }
          os << ")";
        }
      },
      _vector);
}

std::ostream &operator<<(std::ostream &os, ApplicationData app_data) {
  os << "Параметры приложения: \n"
     << "\tПсевдоним: " << app_data.get_pseudo() << "\n"
     << "\tТип вектора: " << app_data.get_type() << "\n"
     << "\tВектор: ";
  app_data.print_vector(os);
  os << "\n";
  return os;
}

std::ostream &operator<<(std::ostream &os, VectorType type) {
  switch (type) {
  case VectorType::CHAR:
    os << "char";
    break;
  case VectorType::FLOAT:
    os << "float";
    break;
  case VectorType::INT:
    os << "int";
    break;
  case VectorType::UNDEFINED:
    os << "undefined";
    break;
  default:
    os << "undefined";
    break;
  }
  return os;
}

void ApplicationData::set_vector(char a, char b, char c, char d) {
  if (_type != VectorType::CHAR) {
    throw std::logic_error(
        "Невозможно установить char вектор: текущий тип не CHAR");
  }
  if (auto arr = std::get_if<CharArray>(&_vector)) {
    (*arr)[0] = a;
    (*arr)[1] = b;
    (*arr)[2] = c;
    (*arr)[3] = d;
  } else {
    throw std::logic_error("Внутренняя ошибка: variant не содержит CharArray");
  }
}

void ApplicationData::set_vector(int a, int b, int c, int d) {
  if (_type != VectorType::INT) {
    throw std::logic_error(
        "Невозможно установить int вектор: текущий тип не INT");
  }
  if (auto arr = std::get_if<IntArray>(&_vector)) {
    (*arr)[0] = a;
    (*arr)[1] = b;
    (*arr)[2] = c;
    (*arr)[3] = d;
  } else {
    throw std::logic_error("Внутренняя ошибка: variant не содержит IntArray");
  }
}

void ApplicationData::set_vector(float a, float b, float c, float d) {
  if (_type != VectorType::FLOAT) {
    throw std::logic_error(
        "Невозможно установить float вектор: текущий тип не FLOAT");
  }
  if (auto arr = std::get_if<FloatArray>(&_vector)) {
    (*arr)[0] = a;
    (*arr)[1] = b;
    (*arr)[2] = c;
    (*arr)[3] = d;
  } else {
    throw std::logic_error("Внутренняя ошибка: variant не содержит FloatArray");
  }
}

std::array<float, 4> ApplicationData::to_float_array() const {
  if (_type == VectorType::UNDEFINED) {
    throw std::logic_error("Невозможно преобразовать undefined вектор в float");
  }
  std::array<float, 4> result{};
  std::visit(
      [&result](const auto &v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (!std::is_same_v<T, std::monostate>) {
          for (size_t i = 0; i < 4; ++i) {
            result[i] = static_cast<float>(v[i]);
          }
        }
      },
      _vector);
  return result;
}

void ApplicationData::set_vector_from_float(const std::array<float, 4> &farr) {
  switch (_type) {
  case VectorType::CHAR: {
    CharArray arr;
    for (size_t i = 0; i < 4; ++i) {
      float val = farr[i];
      int ival = static_cast<int>(std::round(val));
      if (ival < CHAR_MIN || ival > CHAR_MAX) {
        throw std::out_of_range("Значение вне диапазона char: " +
                                std::to_string(val));
      }
      arr[i] = static_cast<char>(ival);
    }
    _vector = arr;
    break;
  }
  case VectorType::INT: {
    IntArray arr;
    for (size_t i = 0; i < 4; ++i) {
      arr[i] = static_cast<int>(std::round(farr[i]));
    }
    _vector = arr;
    break;
  }
  case VectorType::FLOAT: {
    FloatArray arr;
    for (size_t i = 0; i < 4; ++i) {
      arr[i] = farr[i];
    }
    _vector = arr;
    break;
  }
  default:
    throw std::logic_error("Нельзя установить вектор для типа UNDEFINED");
  }
}
