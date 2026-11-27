#include "basicsan.h"
#include "geheugen.h"

int getIntegerVariable(BASICSanProgram* prog, BASICSanToken* tok){
    if(tok->tokentype==BASICSAN_TOKEN_TYPE_NUMBER){
        return atoi(tok->token);
    }else if(tok->tokentype==BASICSAN_TOKEN_TYPE_OTHER){
        BASICSanVariable* var = getVariable(prog,tok->token);
        if(var->variable_type==BASICSAN_TOKEN_TYPE_NUMBER){
            return var->ivalue;
        }
        panic(prog,tok,BASICSAN_ERROR_WRONGTY);
    }
    panic(prog,tok,BASICSAN_ERROR_WRONGTY);
}