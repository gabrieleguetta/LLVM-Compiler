#ifndef TABLE
#define TABLE

#include "hw3_output.hpp"
#include "identifier.hpp"
#include <string>
#include <deque>
#include <stack>
#include <map>

class table
{
public:
    std::deque<identifier> scope;   //deque<identifier> is the type of a single table
    bool isLoop;
    std::map<std::string, identifier> tree;

    /*** explicit constructor - sets isLoop = is_loop ***/
    table();
    explicit table(bool is_loop);
    ~table() = default;

    /*** prints the current scope ***/
    void printTable();
};

#endif