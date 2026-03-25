#include "application_data.h"
#include <iomanip>
#include <string>

void ApplicationData::set_pseudo(const std::string &pseudo) {
  _pseudo = pseudo;
}

std::string ApplicationData::get_pseudo() const { return _pseudo; }

void ApplicationData::set_type(VectorType type) { _type = type; }

VectorType ApplicationData::get_type() const { return _type; }

void ApplicationData::print_vector(std::ostream &os) const {
  switch (_type) {
  case VectorType::CHAR:
    for (float v : _vector) {
      os << static_cast<char>(v) << ' ';
    }
    break;
  case VectorType::INT:
    for (float v : _vector) {
      os << static_cast<int>(v) << ' ';
    }
    break;
  case VectorType::FLOAT:
    os << std::fixed << std::setprecision(2);
    for (float v : _vector) {
      os << v << ' ';
    }
    break;
  default:
    os << "undefined";
  }
}
