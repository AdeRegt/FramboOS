#include "basicsan.h"
#include "geheugen.h"

BASICSanToken* getLabel(BASICSanProgram* prog,BASICSanToken* tok){
    BASICSanToken* tak = prog->token;
	while(tak->next){
        if(tak->tokentype==BASICSAN_TOKEN_TYPE_OTHER){
            if(strcmp(tak->token,BASICSAN_OPERATOR_LABEL)==0){
                tak = tak->next;
                if(strcmp(tak->token,tok->token)==0){
                    return tak;
                }
            }
        }
        tak = tak->next;
    }
    panic(prog,tok,BASICSAN_ERROR_NOLABEL);
}