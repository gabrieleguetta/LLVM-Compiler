#ifndef hw3_DATA
#define hw3_DATA

#include "bp.hpp"
#include "symbol_table.hpp"
#include "hw3_output.hpp"
#include "memory.hpp"
#include <string>
#include <vector>
#include <stdexcept>
#include <iostream>

typedef pair<int,BranchLabelIndex> comp_type;
typedef vector<comp_type> comp_list;

// node
class Node {
public:
	std::string type = "";
	std::string id = "";
	int num = 0;
	int value = 0;
	std::string id2 = "";
	std::string place = "";
	comp_list false_list;
	comp_list true_list;
	comp_list next_list;
	std::string quad;
	Node(const std::string &_type);
	static Node *Id(const std::string &_id);
	static Node *Num(const std::string &_num);
	bool is_jump = false;
};

#define YYSTYPE Node*

// types
const std::string __TypeInt = "INT";
const std::string __TypeByte = "BYTE";
const std::string __TypeBool = "BOOL";
const std::string __TypeString = "STRING";
const std::string __TypeVoid = "VOID";
const std::string __TypeUndefined = "UNDEFINED";

// checking
void check_bool(int _lineno, const std::string &_type);
void check_num(int _lineno, const std::string &_type);

// memory
int offset_next();
bool is_id(const std::string& _type);
std::string check_id_defined(int _lineno, const std::string &_id);
std::string check_id_not_defined(int _lineno, const std::string &_id);
void check_type_not_defined(int lineno, const std::string &_type);
void insert(int _lineno, const string &_id, const string &_type);
void assign(int _lineno, Node *_elem, Node* id, Node *_exp);
void insert_and_assign(int _lineno, const std::string &_id, const std::string &_type, Node *_exp);
void change_boolean(Node *_exp);
void unchange_boolean(Node *_exp);

// creations
Node *new_id(int _lineno, const std::string &_id);
Node *new_node(const std::string &_type);
Node *new_node(int _lineno, const std::string &_type, int _value);
Node *new_bool(int _lineno, const std::string &_type);
Node *new_bool(int _lineno, const std::string &_type1, const std::string &_type2);
Node *new_relop(int _lineno, const Node *_exp1, const Node *_exp2, const Node *_type_relop);
Node *new_num(int _lineno, const std::string &_type1, const std::string &_type2);

// blocks
void start_block();
void end_block(Node *_elem, const Node *_exp);

// print global scope
void print_global();
void print_functions();

// conditions
void start_condition(int _lineno, Node *_elem, Node *_exp, const Node *_m);
void end_condition();
void end_condition(Node *_elem, const Node *_exp, const Node *_state);
void end_condition(Node *_elem, const Node *_exp, const Node *_n, const Node *_m, const Node *_state1, const Node *_state2);

// loops
void do_break(int _lineno, Node *_elem);
void do_continue(int _lineno, Node *_elem);
void start_loop(int _lineno, Node *_elem, Node *_exp, const Node *_m1, const Node *_m2);
void end_loop();
void end_loop(Node *_elem, const Node *_exp, const Node *_n, const Node *_state);
void end_loop(Node *_elem, const Node *_exp, const Node *_m, const Node *_n, const Node *_state1, const Node *_state2);

	
// functions
void read_argument(int _lineno, const std::string &_id, const std::string &_type);
void start_function(int _lineno, const std::string &_type, const std::string &_id);
void now_function();
void end_function(Node *_state, const Node *_m);
void do_return(int _lineno);
void do_return(int _lineno, Node *_exp);

// call
void start_call(int _lineno, const std::string &_id);
void read_call_argument(Node *_type);
Node *end_call(int _lineno);
void code_for_call(Node *_elem, Node *_call);

// general
void find_main();
void code_for_statement(Node *_state, Node *_state1);
void code_for_statement(Node *_state, Node *_m, Node *_state1, Node *_state2);
void code_for_string(const Node *_string);

// code
Node *new_m();
Node *new_n();
void print_buffer();
void code_for_true(Node *exp);
void code_for_false(Node *exp);
void code_for_and(Node *exp, Node *m, Node *exp1, Node *exp2);
void code_for_or(Node *exp, Node *m, Node *exp1, Node *exp2);
void code_for_not(Node *exp, Node *exp1);


//arithmetic expressions
/*** generates the code for a single arithmetic operation
 * operation_type=0 -> add
 * operation_type=1 -> sub
 * operation_type=2 -> mul
 * operation_type=3 -> div
 * the target is exp and the two operands are exp1 and exp2
 * IMPORTANT: the function uses the fields 'place' and 'type' of exp1 and exp2
 * ***/
void generateArithmeticOperation(int operation_type, Node* exp, Node* exp1, Node* exp2);


/*** initializes Node Exp given a Node ID
 * IMPORTANT: the function uses the field 'id' of exp1
 * ***/
void expId(Node* exp, Node* exp1);

/*** emits a command that stores an absolute value (NUM or NUM B) in a temporary variable
 *  if x = 0 then exp1 is int, otherwise exp1 is byte
 * IMPORTANT: the function uses the field 'num' of exp1
 * ***/
void generateNewAbsolute(Node* exp, Node* exp1, int x);


//UNUSED
/*** gets a Node:
 *      if it's a temporary variable it returns Node->value
 *      if it's a function argument or local variable it looks for it in the symbol table and returns its value
 *      IMPORTANT: the function uses the fields 'value' and 'id' of exp
 *      ***/
int getValue(Node* exp);

//UNUSED
/***
 *  generates the assignment for Int and Byte local variables
 *  IMPORTANT: the function uses the fields 'id' of Id, and 'place' and 'value' of exp
 * ***/
void generateAssignIntByte(Node* Id, Node* exp);

//UNUSED
/***
 * Deals with the rule Exp -> LPAREN Exp RPAREN
 * IMPORTANT: the function uses the fields 'id2', 'place', 'value' and 'type' of exp2
 * ***/
void passThroughParentheses(Node* exp1, Node* exp2);


#endif // hw3_DATA
