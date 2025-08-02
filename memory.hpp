#ifndef hw5_MEMORY
#define hw5_MEMORY

#include <string>
#include "bp.hpp"
#include <iostream>

/*** creates a new identifier of the form "%var_" for a local variable and returns it ***/
std::string freshVar();

/*** creates a new identifier of the form "%temp_" for a temporary variable and returns it ***/
std::string freshTemp();

/*** creates a new identifier of the form "label_" and returns it ***/
std::string freshLabel();


#endif
