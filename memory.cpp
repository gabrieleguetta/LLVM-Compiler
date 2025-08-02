#include "memory.hpp"


std::string freshVar() {
  static unsigned long var_index = 0;
  std::string res = std::string("%var") + std::to_string(var_index);
  var_index++;
  return res;
}


std::string freshTemp(){
    static unsigned long temp_index = 0;
    std::string res = std::string("%temp") + std::to_string(temp_index);
    temp_index++;
    return res;
}

std::string freshLabel() {
  static unsigned long label_index = 0;
  std::string res = std::string("label") + std::to_string(label_index);
  label_index++;
  return res;
}

