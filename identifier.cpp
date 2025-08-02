#include "identifier.hpp"

identifier::identifier(std::string name_, std::string  type_, const int& offset_, std::string var_name_, int value_):
    name(name_),
    type(type_),
    offset(offset_),
    var_name(var_name_),
    value(value_)
{}
