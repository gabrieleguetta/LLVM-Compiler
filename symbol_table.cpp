#include "symbol_table.hpp"

symbol_table::symbol_table(){
    this->tablesPush();
    identifier print = identifier("print", "(STRING)->VOID", 0);
	print.var_name = "@print";
    identifier printi = identifier("printi", "(INT)->VOID", 0);
	printi.var_name = "@printi";
    tablesInsertInCurrTable(print);
    tablesInsertInCurrTable(printi);
    offsetsPush(0);
}

symbol_table::~symbol_table(){
    this->tablesPop();
}

void symbol_table::tablesPush(bool isLoop){
    table new_table = table(isLoop);
    tables.push_back(new_table);
}

void symbol_table::tablesPop(){
    tables.pop_back();
}

table& symbol_table::tablesTop(){
    return tables.back();
}

void symbol_table::offsetsPush(int offset){
    offsets.push(offset);
}

void symbol_table::offsetsPop(){
    offsets.pop();
}

int symbol_table::offsetsTop(){
    return offsets.top();
}

void symbol_table::offsetsPlusPlus() {
    int new_offset = offsetsTop()+1;
    offsetsPop();
    offsetsPush(new_offset);
}

void symbol_table::tablesInsertInCurrTable(const identifier& id){
    symbol_table::tablesTop().scope.push_back(id);

    symbol_table::tablesTop().tree.insert(std::pair<string,identifier> (id.name,id));
}

std::string symbol_table::isDeclared(const std::string& id){
    for(int i=(int)tables.size()-1; i>=0; i--){
        auto iter = tables[i].tree.find(id);
        if(iter != tables[i].tree.end()) return iter->second.type;
        /*for(int j=0; j<tables[i].scope.size(); j++){
            if(tables[i].scope[j].name==id) return tables[i].scope[j].type;
        }*/
    }
    return "UNDEFINED";
}

identifier *symbol_table::isDeclaredFull(const std::string& id){
    for(int i=(int)tables.size()-1; i>=0; i--){
        auto iter = tables[i].tree.find(id);
        if(iter != tables[i].tree.end()) return &(iter->second);
        /*for(int j=0; j<tables[i].scope.size(); j++){
            if(tables[i].scope[j].name==id) return tables[i].scope[j].type;
        }*/
    }
    return nullptr;
}

void symbol_table::printScope() {
    tablesTop().printTable();
}

identifier& symbol_table::ithIdInScope(int i){
    return tablesTop().scope[i-1];
}

bool symbol_table::isLoop() {
    for(int i=(int)tables.size()-1; i>=0; i--){
         if(tables[i].isLoop) return true;
    }
	return false;
}