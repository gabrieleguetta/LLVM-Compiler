#include "data.hpp"
#include <fstream>

using std::string;
using std::vector;

CodeBuffer &_code_buffer_ = CodeBuffer::instance();
int _num_quad_ = 0;

void do_emit(const std::string &code, int n = 1) {
	_code_buffer_.emit(code);
	_num_quad_++;
}

comp_type _new_quad_(BranchLabelIndex bli) {
	return comp_type(_num_quad_, bli);
}

static comp_list _do_list_(comp_type item) {
	return CodeBuffer::makelist(item);
}

static comp_list _do_merge_(const comp_list &l1, const comp_list &l2) {
	return CodeBuffer::merge(l1, l2);
}

string do_label() {
	do_emit("br label @");
	string res = _code_buffer_.genLabel();
	_code_buffer_.bpatch(_do_list_(comp_type(_num_quad_-1, FIRST)), res);
	_num_quad_++;
	return res;
}

symbol_table _symbol_table_= symbol_table();

// the current number of variables in the function.
// I think you need to add field in identifier with num_var
int _num_var_ = 0;

// the name of the stack
string _stack_ = "";

void code_for_printi(string var_name);
void code_for_print();
int store_memory(const string& value, int loc = _num_var_);
string load_memory(int loc);

/***************************************************************************************
									CLASSES PART
***************************************************************************************/

Node *Node::Id(const string &_id) {
    Node *res = new Node(__TypeUndefined);
    res->id = _id;
    return res;
}

Node *Node::Num(const string &_num) {
    Node *res = new Node(__TypeUndefined);
    try {
        res->num = std::stoi(_num);
    } catch (std::invalid_argument const &e) {
        res->num = 0;
    }
    return res;
}

Node::Node(const std::string &_type) {
    type = _type;
}

/***************************************************************************************
									CHECKING PART
***************************************************************************************/

void check_bool(int _lineno, const string &_type) {
    if (_type != __TypeBool) {
        output::errorMismatch(_lineno);
        exit(1);
    }
}

void check_num(int _lineno, const string &_type) {
    if (_type != __TypeInt && _type != __TypeByte) {
        output::errorMismatch(_lineno);
        exit(1);
    }
}

void check_assign(int _lineno, const string &_type1, const string &_type2) {
    if (_type1 != _type2 && !(_type1 == __TypeInt && _type2 == __TypeByte)) {
        output::errorMismatch(_lineno);
        exit(1);
    }
}

/***************************************************************************************
									BOOLEAN PART
***************************************************************************************/

void change_boolean(Node *_exp) {
	if (_exp->type.compare(__TypeBool) || _exp->is_jump == false)
		return;
	string label_t = do_label();
	comp_list new_list = _do_list_(_new_quad_(FIRST));
	do_emit("br label @");
	string label_f = _code_buffer_.genLabel();
	_num_quad_++;
	new_list = _do_merge_(_do_list_(_new_quad_(FIRST)), new_list);
	do_emit("br label @");
	string new_label = _code_buffer_.genLabel();
	_num_quad_++;
	string new_var = freshTemp();
	do_emit(new_var + " = phi i32 [0, %" + label_f + "], [1, %" + label_t + "]");
	_code_buffer_.bpatch(new_list, new_label);
	_code_buffer_.bpatch(_exp->true_list, label_t);
	_code_buffer_.bpatch(_exp->false_list, label_f);
	_exp->place = new_var;
}

void unchange_boolean(Node *_exp) {
	if (_exp->type.compare(__TypeBool) || _exp->is_jump == true)
		return;
	string cond = freshTemp(), var = freshVar();
	do_emit(cond + " = icmp eq i32 1, " + _exp->place);
	comp_list true_jump = _do_list_(_new_quad_(FIRST));
	comp_list false_jump = _do_list_(_new_quad_(SECOND));
	do_emit("br i1 " + cond + ", label @, label @");
	string label1 = do_label();
	_exp->true_list = _do_list_(_new_quad_(FIRST));
	do_emit("br label @");
	string label2 = do_label();
	_exp->false_list = _do_list_(_new_quad_(FIRST));
	do_emit("br label @");
	_code_buffer_.bpatch(true_jump, label1);
	_code_buffer_.bpatch(false_jump, label2);
	_exp->is_jump = true;
}

void boolean_assign(Node *elem, const Node *exp) {
	elem->place = freshVar();
	_code_buffer_.bpatch(exp->true_list, do_label());
	do_emit(elem->place + " = add i1 0, 1");
	_code_buffer_.bpatch(exp->false_list, do_label());
	do_emit(elem->place + " = add i1 0, 0");
}

void code_for_true(Node *exp) {
	exp->true_list.push_back(_new_quad_(SECOND));
	do_emit("br label @");
	exp->is_jump = true;
}

void code_for_false(Node *exp) {
	exp->false_list.push_back(_new_quad_(SECOND));
	do_emit("br label @");
	exp->is_jump = true;
}

void code_for_and(Node *exp, Node *m, Node *exp1, Node *exp2) {
	unchange_boolean(exp1);
	unchange_boolean(exp2);
	exp->false_list = _do_merge_(exp1->false_list, exp2->false_list);
	exp->true_list = exp2->true_list;
	_code_buffer_.bpatch(exp1->true_list, m->quad);
	exp->is_jump = true;
}

void code_for_or(Node *exp, Node *m, Node *exp1, Node *exp2) {
	unchange_boolean(exp1);
	unchange_boolean(exp2);
	exp->true_list = _do_merge_(exp1->true_list, exp2->true_list);
	exp->false_list = exp2->false_list;
	_code_buffer_.bpatch(exp1->false_list, m->quad);
	exp->is_jump = true;
}

void code_for_not(Node *exp, Node *exp1) {
	unchange_boolean(exp1);
	exp->true_list = exp1->false_list;
	exp->false_list = exp1->true_list;
	exp->is_jump = true;
}

/***************************************************************************************
									MEMORY PART
***************************************************************************************/

// function for store variables.
// get: value - the name of the register which contains the value.
// ret: none
int store_memory(const string& value, int loc) {
    string tmp_name = freshVar();
	do_emit(tmp_name + " = getelementptr [50 x i32], [50 x i32]* "
				+ _stack_ + ", i32 0, i32 " + std::to_string(loc));
	do_emit("store i32 " + value + ", i32* " + tmp_name);
	if (loc == _num_var_)
		_num_var_++;
	return _num_var_ - 1;
}

// function for load variables.
// get: curr_var - the location of variable in the stack.
// ret: res_name/temp - name of register which contain the value.
string load_memory(int loc) {
	string tmp_name = freshVar(), res_name = freshVar();
	do_emit(tmp_name + " = getelementptr [50 x i32], [50 x i32]* "
				+ _stack_ + ", i32 0, i32 " + std::to_string(loc));
	do_emit(res_name + " = load i32, i32* " + tmp_name);
	return res_name;
}

int offset_next() {
    return _symbol_table_.offsetsTop() + 1;
}

bool is_id(const std::string& _type) {
    return _type.find("->") == string::npos;
}

string check_id_defined(int _lineno, const string &_id) {
    string res = _symbol_table_.isDeclared(_id);
    if (res == __TypeUndefined || !is_id(res)) {
        output::errorUndef(_lineno, _id);
        exit(1);
    }
    return res;
}

string check_id_not_defined(int _lineno, const string &_id) {
    string res = _symbol_table_.isDeclared(_id);
    if (res != __TypeUndefined) {
        output::errorDef(_lineno, _id);
        exit(1);
    }
    return res;
}

void check_type_not_defined(int lineno, const string &type){
    if(type != "int" && type != "bool" && type != "byte" && type != "string"){
        output::errorSyn(lineno);
        exit(1);
    }
}

bool is_storable(const string &_type) {
	return !(_type.compare(__TypeInt) && _type.compare(__TypeByte) && _type.compare(__TypeBool));
}

void insert(int _lineno, const string &_id, const string &_type) {
    //check_type_not_defined(_lineno, _type);
    check_id_not_defined(_lineno, _id);
    identifier _identifier_(_id, _type, _symbol_table_.offsetsTop());
    if (is_storable(_type)) {
        std::string reg = freshVar();
        do_emit(reg + " = add i32 0, 0");
        _identifier_.num_var = store_memory(reg);
    }
    _symbol_table_.tablesInsertInCurrTable(_identifier_);
    _symbol_table_.offsetsPlusPlus();
}

void assign(int _lineno, Node *_elem, Node* _id, Node *_exp) {
    check_assign(_lineno, check_id_defined(_lineno, _id->id), _exp->type);
	change_boolean(_exp);
    store_memory(_exp->place, _symbol_table_.isDeclaredFull(_id->id)->num_var);
}

void insert_and_assign(int _lineno, const std::string &_id, const std::string &_type, Node *_exp) {
    //check_type_not_defined(_lineno, _type);
    check_id_not_defined(_lineno, _id);
    check_assign(_lineno, _type, _exp->type);
    identifier _identifier_(_id, _type, _symbol_table_.offsetsTop());
	change_boolean(_exp);
    std::string reg = freshVar();
    do_emit(reg + " = add i32 0, " + _exp->place);
    _identifier_.num_var = store_memory(reg);
    _symbol_table_.tablesInsertInCurrTable(_identifier_);
    _symbol_table_.offsetsPlusPlus();
}

/***************************************************************************************
									CREATION PART
***************************************************************************************/

Node *new_node(const std::string &_type) {
    return new Node(_type);
}

Node *new_node(int _lineno, const std::string &_type, int _value) {
    if (_type == __TypeByte && (_value < 0 || _value > 255)) {
        output::errorByteTooLarge(_lineno, std::to_string(_value));
        exit(1);
    }
    return new Node(_type);
}

Node *new_id(int _lineno, const std::string &_id) {
    return new Node(check_id_defined(_lineno, _id));
}

Node *new_bool(int _lineno, const std::string &_type) {
    check_bool(_lineno, _type);
    return new Node(__TypeBool);
}

Node *new_bool(int _lineno, const std::string &_type1, const std::string &_type2) {
    check_bool(_lineno, _type1);
    check_bool(_lineno, _type2);
    return new Node(__TypeBool);
}

Node *new_relop(int _lineno, const Node *_exp1, const Node *_exp2, const Node *_type_relop) {
    check_num(_lineno, _exp1->type);
    check_num(_lineno, _exp2->type);
    Node *new_exp = new Node(__TypeBool);
	string var_name = freshTemp(), code;
	if((_exp1->type == __TypeByte) && (_exp2->type == __TypeByte)) {
		string temp1 = freshTemp(), temp2 = freshTemp();
		do_emit(temp1 + " = trunc i32 " + _exp1->place + " to i8");
		do_emit(temp2 + " = trunc i32 " + _exp2->place + " to i8");
		code = "i8 " + temp1 + ", " + temp2;
	} else {
		code = "i32 " + _exp1->place + ", " + _exp2->place;
	}
	if (_type_relop->id.compare("==") == 0)
		do_emit(var_name + " = icmp eq " + code);
	else if (_type_relop->id.compare(">=") == 0)
		do_emit(var_name + " = icmp uge " + code);
	else if (_type_relop->id.compare("<=") == 0)
		do_emit(var_name + " = icmp ule " + code);
	else if (_type_relop->id.compare("!=") == 0)
		do_emit(var_name + " = icmp ne " + code);
	else if (_type_relop->id.compare(">") == 0)
		do_emit(var_name + " = icmp ugt " + code);
	else if (_type_relop->id.compare("<") == 0)
		do_emit(var_name + " = icmp ult " + code);
	new_exp->true_list = _do_list_(_new_quad_(FIRST));
	new_exp->false_list = _do_list_(_new_quad_(SECOND));
	do_emit("br i1 " + var_name + ", label @, label @");
	new_exp->is_jump = true;
	return new_exp;
}

Node *new_num(int _lineno, const std::string &_type1, const std::string &_type2) {
    check_num(_lineno, _type1);
    check_num(_lineno, _type2);
    string type;
    if (_type1 == __TypeInt || _type2 == __TypeInt)
        type = __TypeInt;
    else
        type = __TypeByte;
    return new Node(type);
}

/***************************************************************************************
									BLOCK PART
***************************************************************************************/

void start_block() {
    _symbol_table_.tablesPush();
    _symbol_table_.offsetsPush(_symbol_table_.offsetsTop());
}

void end_block(Node *_elem, const Node *_exp) {
    _symbol_table_.tablesPop();
    _symbol_table_.offsetsPop();
	_elem->next_list = _exp->next_list;
	_elem->true_list = _exp->true_list;
	_elem->false_list = _exp->false_list;
}



/***************************************************************************************
									GLOBAL PART
***************************************************************************************/

void print_global(){
	
}

/***************************************************************************************
									CONDITION PART
***************************************************************************************/

void start_condition(int _lineno, Node *_elem, Node *_exp, const Node *_m) {
	check_bool(_lineno, _exp->type);
	_symbol_table_.tablesPush();
	_symbol_table_.offsetsPush(_symbol_table_.offsetsTop());
	_elem->quad = _m->quad;
	_elem->true_list = _exp->true_list;
	_elem->false_list = _exp->false_list;
}

void end_condition() {
	_symbol_table_.tablesPop();
	_symbol_table_.offsetsPop();
}

void end_condition(Node *_elem, const Node *_exp, const Node *_state) {
	_symbol_table_.tablesPop();
	_symbol_table_.offsetsPop();
	_code_buffer_.bpatch(_exp->true_list, _exp->quad);
	_code_buffer_.bpatch(_exp->false_list, do_label());
	_elem->true_list = _state->true_list;
	_elem->false_list = _state->false_list;
	_elem->next_list = _state->next_list;
}

void end_condition(Node *_elem, const Node *_exp, const Node *_n, const Node *_m, const Node *_state1, const Node *_state2) {
	_symbol_table_.tablesPop();
	_symbol_table_.offsetsPop();
	_code_buffer_.bpatch(_exp->true_list, _exp->quad);
	_code_buffer_.bpatch(_exp->false_list, _m->quad);
	_elem->next_list = _do_merge_(_do_merge_(_state1->next_list, _state2->next_list), _n->next_list);
	_elem->true_list = _do_merge_(_state1->true_list, _state2->true_list);
	_elem->false_list = _do_merge_(_state1->false_list, _state2->false_list);
}

void code_for_start_if(Node *exp) {
	_code_buffer_.bpatch(exp->true_list, exp->quad);
	_code_buffer_.bpatch(exp->false_list, do_label());
}

/***************************************************************************************
									LOOP PART
***************************************************************************************/

void do_break(int _lineno, Node *_elem) {
	if (!_symbol_table_.isLoop()) {
		output::errorUnexpectedBreak(_lineno);
		exit(1);
	}
	_elem->false_list.push_back(_new_quad_(FIRST));
	do_emit("br label @");
}

void do_continue(int _lineno, Node *_elem) {
	if (!_symbol_table_.isLoop()) {
		output::errorUnexpectedContinue(_lineno);
		exit(1);
	}
	_elem->true_list.push_back(_new_quad_(FIRST));
	do_emit("br label @");
}

void start_loop(int _lineno, Node *_elem, Node *_exp, const Node *_m1, const Node *_m2) {
	check_bool(_lineno, _exp->type);
	_symbol_table_.tablesPush(true);
	_symbol_table_.offsetsPush(_symbol_table_.offsetsTop());
	_code_buffer_.bpatch(_exp->true_list, _m2->quad);
	_elem->next_list = _exp->false_list;
	_elem->quad = _m1->quad;
}

void end_loop() {
	_symbol_table_.tablesPop();
	_symbol_table_.offsetsPop();
}

void end_loop(Node *_elem, const Node *_exp, const Node *_n, const Node *_state) {
	_symbol_table_.tablesPop();
	_symbol_table_.offsetsPop();
	_code_buffer_.bpatch(_n->next_list, _exp->quad);
	_code_buffer_.bpatch(_state->true_list, _exp->quad);
	_elem->next_list = _do_merge_(_state->next_list, _do_merge_(_state->false_list, _exp->next_list));
}

void end_loop(Node *_elem, const Node *_exp, const Node *_m, const Node *_n, const Node *_state1, const Node *_state2) {
	_symbol_table_.tablesPop();
	_symbol_table_.offsetsPop();
	_code_buffer_.bpatch(_n->next_list, _exp->quad);
	_code_buffer_.bpatch(_exp->next_list, _m->quad);
	_elem->next_list = _do_merge_(_state2->next_list, _state1->false_list);
	_elem->false_list = _state2->false_list;
	_elem->true_list = _state2->true_list;
	_code_buffer_.bpatch(_state1->next_list, _exp->quad);
	_code_buffer_.bpatch(_state1->true_list, _exp->quad);
}

/***************************************************************************************
									FUNCTION PART
***************************************************************************************/

string function_type;
string function_name;
vector<string> function_ids;
vector<string> function_types;
string *function_declered;

std::string freshFunc() {
  static unsigned long func_index = 0;
  std::string res = std::string("@func") + std::to_string(func_index);
  func_index++;
  return res;
}

void read_argument(int _lineno, const string &_id, const string &_type) {
	if (_symbol_table_.isDeclared(_id) != __TypeUndefined) {
		output::errorDef(_lineno, _id);
		exit(1);
	}
    for (int i = function_ids.size() - 1; i >= 0; i--) {
        if (function_ids[i] == _id) {
            output::errorDef(_lineno, _id);
            exit(1);
        }
    }
    function_ids.push_back(_id);
    function_types.push_back(_type);
}

void start_function(int _lineno, const string &_type, const std::string &_id) {
    function_type = _type;
    function_ids.clear();
    function_types.clear();
    function_name = _id;
    if (_symbol_table_.isDeclared(_id) != __TypeUndefined) {
        output::errorDef(_lineno, _id);
        exit(1);
    }
}

void now_function() {
    function_declered = new string(output::makeFunctionType(function_type, function_types));
    identifier myIdentifier(function_name, *function_declered, 0);
	if (function_name == "main") {
		myIdentifier.var_name = "@main";
	} else {
		myIdentifier.var_name = freshFunc();
	}
    _symbol_table_.tablesInsertInCurrTable(myIdentifier);
    //_symbol_table_.offsetsPlusPlus();  //no need to increase the top of offsets stack when inserting function ids
    delete function_declered;
    _symbol_table_.tablesPush();
    _symbol_table_.offsetsPush(_symbol_table_.offsetsTop());
	string parameters = "";
	if (!function_ids.empty()) {
		parameters = "i32";
		for (int i = 1; i < function_ids.size(); i++)
            parameters += ", i32";
    }
	string func_name_llvm = myIdentifier.var_name;
	string return_type;
	if (is_storable(function_type))
		return_type = "i32";
	else
		return_type = "void";
	do_emit("define " + return_type + " " + func_name_llvm + "(" + parameters + ") {");
	_stack_ = freshVar();
	_num_var_ = 0;
	do_emit(_stack_ + " = alloca [50 x i32]");
    for (int i = 0; i < function_ids.size(); i++) {
        std::string var_name = "%" + std::to_string(i);
        myIdentifier = identifier(function_ids[i], function_types[i], -i-1, var_name);
		myIdentifier.num_var = store_memory("%" + std::to_string(function_ids.size() - i - 1));
        _symbol_table_.tablesInsertInCurrTable(myIdentifier);
        //_symbol_table_.offsetsPlusPlus();    //no need to increase the top of offsets stack when inserting function args
    }
}


void end_function(Node *_state, const Node *_m) {
    _symbol_table_.tablesPop();
    _symbol_table_.offsetsPop();
	_code_buffer_.bpatch(_state->next_list, _m->quad);
	if (is_storable(function_type))
		do_emit("ret i32 0");
	else
		do_emit("ret void");
	do_emit("}");
}

void do_return(int _lineno) {
    check_assign(_lineno, function_type, __TypeVoid);
    do_emit("ret void");
}

void do_return(int _lineno, Node *_exp) {
    check_assign(_lineno, function_type, _exp->type);
	change_boolean(_exp);
    do_emit("ret i32 " + _exp->place);
}

void find_main() {
    if (_symbol_table_.isDeclared("main") != "()->VOID") {
        output::errorMainMissing();
        exit(1);
    }
}

/***************************************************************************************
									CALL PART
***************************************************************************************/

vector<vector<string>> call_arguments;
vector<string> call_type;
vector<string> call_name;
vector<string> call_buffer;

string check_call_defined(int _lineno, const string &_id) {
    string res = _symbol_table_.isDeclared(_id);
    if (res == __TypeUndefined) {
        output::errorUndefFunc(_lineno, _id);
        exit(1);
    }
    if (is_id(res)) {
        output::errorUndefFunc(_lineno, _id);
        exit(1);
    }
    return res;
}

void start_call(int _lineno, const std::string &_id) {
    call_type.push_back(_symbol_table_.isDeclared(_id));
    call_name.push_back(_id);
    vector<string> elem;
    call_arguments.push_back(elem);
	call_buffer.push_back("");
}

void read_call_argument(Node *_exp) {
	change_boolean(_exp);
    call_arguments.back().push_back(_exp->type);
	string &cb = call_buffer.back();
	string tmp = "i32 " + _exp->place;
	if (call_buffer.back().size())
		tmp += ", ";
	call_buffer.back() = tmp + call_buffer.back();
}

bool check_good_call(const string &_arg, const string &_rarg) {
    deque<string> arg;
    deque<string> rarg;
    for (int i = 0, j = 0; i < _arg.size(); i++) {
        if (_arg[i] == '(') {
           j = i + 1;
           continue;
        }
        if (_arg[i] == ',' || _arg[i] == ')') {
           string res = string(_arg, j, i - j);
           arg.push_back(res);
           j = i + 1;
        }
    }
    for (int i = 0, j = 0; i < _rarg.size(); i++) {
        if (_rarg[i] == '(') {
           j = i + 1;
           continue;
        }
        if (_rarg[i] == ',' || _rarg[i] == ')') {
           string res = string(_rarg, j, i - j);
           rarg.push_back(res);
           j = i + 1;
        }
    }
    if (arg.size() != rarg.size())
        return false;
    for (int i = 0; i < arg.size(); i++) {
        if (arg[i].compare(rarg[i]) != 0 && (arg[i].compare(__TypeInt) != 0 || rarg[i].compare(__TypeByte) != 0)) {
            return false;
        }
    }
    return true;
}

Node *end_call(int _lineno) {
    check_call_defined(_lineno, call_name.back());
    int i, j;
    string args, curr_word;
    vector<string> argTypes;
    for (i = 0; i < call_type.back().size(); i++) {
        if(call_type.back()[i] == '>') {
            i++;
            break;
        }
    }
    string retType = call_type.back().substr(i, call_type.back().size() - i);
    if (!check_good_call(call_type.back(), output::makeFunctionType(retType, call_arguments.back()))) {
        args = call_type.back().substr(0, i-2);
        curr_word = "";
        for(j=1; j<args.size() ;j++){
            if(args[j]==')' || args[j] == ','){
                argTypes.push_back(curr_word);
                curr_word = "";
                continue;
            }
            if(args[j]==')'){
                argTypes.push_back(curr_word);
                break;
            }
            curr_word.push_back(args[j]);
        }
        output::errorPrototypeMismatch(_lineno, call_name.back(), argTypes);
        exit(1);
    }
	Node* call_node = new Node(retType);
	if(call_name.back().compare("print") == 0) {
		code_for_print();
	} else if (is_storable(retType)) {
		call_node->place = freshVar();
		string cb = call_node->place + " = call i32 ";
		cb += _symbol_table_.isDeclaredFull(call_name.back())->var_name;
		cb += "(" + call_buffer.back() + ")";
		do_emit(cb);
	} else {
		string cb = "call void ";
		cb += _symbol_table_.isDeclaredFull(call_name.back())->var_name;
		cb += "(" + call_buffer.back() + ")";
		do_emit(cb);
	}
    call_arguments.pop_back();
    call_type.pop_back();
    call_name.pop_back();
    call_buffer.pop_back();
    return call_node;
}

void code_for_call(Node *_elem, Node *_call) {
	_elem->place = _call->place;
	unchange_boolean(_elem);
}

/***************************************************************************************
									PRINT PART
***************************************************************************************/

#include <map>
using std::map;

string last_string_name = "";
int last_string_size = 0;
const string error_divide_by_zero = "Error division by zero";

void print_functions() {
	_code_buffer_.emitGlobal("@.int_specifier = constant [4 x i8] c\"%d\\0A\\00\"");
	_code_buffer_.emitGlobal("@.str_specifier = constant [4 x i8] c\"%s\\0A\\00\"");
	_code_buffer_.emitGlobal("@.divide_by_zero = constant [" + std::to_string(error_divide_by_zero.size()+1) + " x i8] c\"" + error_divide_by_zero + "\\00\"");
	do_emit("declare i32 @printf(i8*, ...)");
	do_emit("declare void @exit(i32)");
	do_emit("define void @printi(i32) {");
	do_emit("call i32 (i8*, ...) @printf(i8* getelementptr ([4 x i8], [4 x i8]* @.int_specifier, i32 0, i32 0), i32 %0)");
	do_emit("ret void");
	do_emit("}");
	do_emit("define void @print(i8*) {");
	do_emit("call i32 (i8*, ...) @printf(i8* getelementptr ([4 x i8], [4 x i8]* @.str_specifier, i32 0, i32 0), i8* %0)");
	do_emit("ret void");
	do_emit("}");
}

void code_for_printi(string var_name) {
	do_emit("call void @printi(i32 " + var_name + ")");
}

void code_for_print() {
	string var_name = last_string_name;
	string var_size = std::to_string(last_string_size);
	do_emit("call void @print(i8* getelementptr ([" + var_size + " x i8], [" + var_size + " x i8]* " + var_name + ", i32 0, i32 0))");
}

void code_for_string(const Node *_string) {
	static int i = 0;
	last_string_name = "@.str" + std::to_string(i);
	i++;
	last_string_size = _string->id.size() - 1;
	_code_buffer_.emitGlobal(last_string_name + " = constant [" + std::to_string(last_string_size) + " x i8] c" + _string->id.substr(0, _string->id.size() - 1) + "\\00\"");
}

/***************************************************************************************
									GENERAL CODE PART
***************************************************************************************/

void print_buffer() {
    _code_buffer_.printGlobalBuffer();
    _code_buffer_.printCodeBuffer();
}

Node *new_m() {
	Node *res = new Node(__TypeUndefined);
	res->quad = do_label();
	return res;
}

Node *new_n() {
	Node *res = new Node(__TypeUndefined);
	res->next_list.push_back(_new_quad_(FIRST));
	do_emit("br label @");
	return res;
}

void code_for_statement(Node *_state, Node *_state1) {
	_state->next_list = _state1->next_list;
	_state->false_list = _state1->false_list;
	_state->true_list = _state1->true_list;
}

void code_for_statement(Node *_state, Node *_m, Node *_state1, Node *_state2) {
	_code_buffer_.bpatch(_state1->next_list, _m->quad);
	_state->next_list = _state2->next_list;
	_state->false_list = _do_merge_(_state1->false_list, _state2->false_list);
	_state->true_list = _do_merge_(_state1->true_list, _state2->true_list);
}


/***************************************************************************************
									ARITHMETIC EXPRESSIONS
***************************************************************************************/

void generateArithmeticOperation(int operation_type, Node* exp, Node* exp1, Node* exp2){
	static int error_label_i = 0;
	
	if(operation_type == 3){
		string cond_reg = freshTemp();
		do_emit(cond_reg + " = icmp eq i32 0, " + exp2->place);
		int curr_quad = _num_quad_;
		do_emit("br i1 " + cond_reg + ", label %error_" + std::to_string(error_label_i) + ", label @");
		do_emit("error_" + std::to_string(error_label_i) + ":");
		last_string_name = "@.divide_by_zero";
		last_string_size = error_divide_by_zero.size()+1;
		code_for_print();
		do_emit("call void @exit(i32 1)");
		_code_buffer_.bpatch(_do_list_(comp_type(curr_quad, SECOND)), do_label());
		error_label_i++;
	}

    if(exp1->type == __TypeInt || exp2->type == __TypeInt) exp->type = __TypeInt;
    else exp->type = __TypeByte;
	
	string code;
	if (exp1->type.compare(__TypeByte) == 0 && exp2->type.compare(__TypeByte) == 0) {
		string temp1 = freshTemp(), temp2 = freshTemp();
        do_emit(temp1 + " = trunc i32 " + exp1->place + " to i8");
        do_emit(temp2 + " = trunc i32 " + exp2->place + " to i8"); // zext
		code = "i8 " + temp1 + ", " + temp2;
	} else {
		code = "i32 " + exp1->place + ", " + exp2->place;
	}

    exp->place = freshTemp();
    switch (operation_type){
        case 0:  //add
            do_emit(exp->place + " = add " + code);
            //exp->value = value1 + value2;
            break;
        case 1:  //sub
            do_emit(exp->place + " = sub " + code);
            //exp->value = value1 - value2;
            break;
        case 2:  //mul
            do_emit(exp->place + " = mul " + code);
            //exp->value = value1 * value2;
            break;
        case 3:  //div
			if (exp1->type.compare(__TypeByte) == 0 && exp2->type.compare(__TypeByte) == 0)
				do_emit(exp->place + " = udiv " + code);
			else
				do_emit(exp->place + " = sdiv " + code);
            //exp->value = value1 / value2;
            break;
        default: ;
    }
	if (exp1->type.compare(__TypeByte) == 0 && exp2->type.compare(__TypeByte) == 0) {
		string temp = freshTemp();
        do_emit(temp + " = zext i8 " + exp->place + " to i32");
		exp->place = temp;
	}
}


void expId(Node* exp, Node* exp1){
    identifier* id = _symbol_table_.isDeclaredFull(exp1->id);
    exp->type = id->type;
    string reg = load_memory(id->num_var);
    exp->place = freshTemp();
    do_emit(exp->place + " = add i32 0, " + reg);
	unchange_boolean(exp);
    //exp->id = id->name;
    //exp->place = id->var_name;
    //exp->value = id->value;
    //exp->id2 = "_TEMP";
}


void generateNewAbsolute(Node* exp, Node* exp1, int x){
    if(x==0) exp->type = __TypeByte;
    else exp->type = __TypeInt;
    exp->place = freshTemp();
    do_emit(exp->place + " = add i32 0, " + std::to_string(exp1->num));
}


int getValue(Node* exp){
    if(exp->id2 == "_TEMP"){  //temporary variable
        return exp->value;
    }else{          //function argument or local variable
        identifier* id = _symbol_table_.isDeclaredFull(exp->id);
        return id->value;
    }
}


void generateAssignIntByte(Node* Id, Node* exp){
    identifier* id = _symbol_table_.isDeclaredFull(Id->id);
    id->var_name = freshVar();
    id->value = exp->value;
    std::string command = id->var_name;
    command += " = add i32 0, " + exp->place;
    _code_buffer_.emit(command);
}

void passThroughParentheses(Node* exp1, Node* exp2){
    if(exp2->type == __TypeInt || exp2->type == __TypeByte){
        exp1->value = exp2->value;
        exp1->type = exp2 ->type;
        exp1->place = exp2->place;
        exp1->id2 = exp2->id2;
    }
}

