#include "table.hpp"

table::table(){
    isLoop = false;
}

table::table(bool is_loop){
    isLoop = is_loop;
}

void table::printTable(){
    output::endScope();
    for(int i=0; i<scope.size(); i++){
        output::printID(scope[i].name, scope[i].offset, scope[i].type);
    }
}