#include "basicsan.h"

char* getStringVariable(BASICSanProgram* prog, BASICSanToken* tok){
    if(tok->tokentype==BASICSAN_TOKEN_TYPE_STRING){
        return tok->token;
    }else if(tok->tokentype==BASICSAN_TOKEN_TYPE_OTHER){
        BASICSanVariable* var = getVariable(prog,tok->token);
        if(var->variable_type==BASICSAN_TOKEN_TYPE_STRING){
            char* wow = (char*) var->svalue;
            return (char*)wow;
        }
        panic(prog,tok,BASICSAN_ERROR_WRONGTY);
    }
    panic(prog,tok,BASICSAN_ERROR_WRONGTY);
}