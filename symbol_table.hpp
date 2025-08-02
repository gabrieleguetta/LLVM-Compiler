#ifndef SYMBOL_TABLE
#define SYMBOL_TABLE

#include "hw3_output.hpp"
#include "identifier.hpp"
#include "table.hpp"
#include <string>
#include <deque>
#include <stack>

class symbol_table
{
private:
    std::deque<table> tables;
    std::stack<int> offsets;
public:
    /*** default constructor:
     * pushes a global scope in the tables stack and inserts the functions print() and printi() in it
     * pushes 0 in the offsets stack
     * isLoop is set to false ***/
    symbol_table();
    ~symbol_table();

    /*** creates and pushes a new table in the tables stack (isLoop = true iff the table's scope we are pushing is a loop) ***/
    void tablesPush(bool isLoop = false);
    /*** pops a table from the tables stack ***/
    void tablesPop();
    /*** returns the table at the top of the tables stack ***/
    table& tablesTop();

    /*** pushes a new offset in the offsets stack ***/
    void offsetsPush(int offset);
    /*** pops an offset from the offsets stack ***/
    void offsetsPop();
    /*** returns the offset at the top of the offsets stack ***/
    int offsetsTop();
    /*** increases by 1 the offset at the top of the stack ***/
    void offsetsPlusPlus();

    /*** pushes a new identifier id in the current table ***/
    void tablesInsertInCurrTable(const identifier& id);

    /*** checks if variable with identifier id is already declared.
     * If yes it returns its type
     * otherwise it returns the string "UNDEFINED" ***/
    std::string isDeclared(const std::string& id);

    /*** checks if variable with identifier id is already declared.
    * If yes it returns a pointer to the identifier
    * otherwise it returns nullptr ***/
    identifier *isDeclaredFull(const std::string& id);

    /*** prints the current scope ***/
    void printScope();
    /*** returns the i-th identifier (in order of declaration) in the current scope ***/
    identifier& ithIdInScope(int i);
    /*** checks if the current scope is a loop (or is inside a loop) ***/
    bool isLoop();
};

#endif
