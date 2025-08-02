#ifndef IDENTIFIER
#define IDENTIFIER

#include <string>


class identifier
{
private:
public:
    std::string name;  //name (identifier) of the variable in FanC
    std::string type;  //type of the variable
    std::string var_name; //name of the variable in LLVM (relevant to local variables only)
    int offset;  //offset of the variable
    int value;  //content of the variable
    int num_var = -1; //location of the id in the LLVM function stack
    explicit identifier(std::string name_, std::string  type_, const int& offset_, std::string var_name_ = "", int value_ = 0);
    ~identifier()=default;
};

#endif
