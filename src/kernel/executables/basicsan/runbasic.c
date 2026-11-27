#include "basicsan.h"
#include "geheugen.h"

void runbasic(char* code,char* filename){
	BASICSanProgram* prog = createBasicProgram(code,filename);
	BASICSanToken* tok = prog->token;
	while(1){
		if(!tok->next){
			break;
		}
		if(tok->token){
			if(strcmp(tok->token,BASICSAN_OPERATOR_PRINT)==0){
				tok = tok->next;
                char* msg = getStringVariable(prog,tok);
				printk("%s\n",msg);
			}else if(strcmp(tok->token,BASICSAN_OPERATOR_END)==0){
				return;
			}else if(strcmp(tok->token,BASICSAN_OPERATOR_SET)==0){
				tok = tok->next;
				BASICSanVariable* var = getVariable(prog,tok->token);
                tok = tok->next;
                if(tok->tokentype==BASICSAN_TOKEN_TYPE_NUMBER){
                    var->ivalue = getIntegerVariable(prog,tok);
                }else if(tok->tokentype==BASICSAN_TOKEN_TYPE_STRING){
                    char* muv = getStringVariable(prog,tok);
                    char* uv = alloc_page();
                    memcpy(uv,tok->token,strlen(muv));
                    var->svalue = uv;
                }else{
                    panic(prog,tok,BASICSAN_ERROR_INVINS);
                }
                var->variable_type = tok->tokentype;
			}else if(strcmp(tok->token,BASICSAN_OPERATOR_LABEL)==0){
				tok = tok->next;
			}else if(strcmp(tok->token,BASICSAN_OPERATOR_ADD)==0){
				tok = tok->next;
                BASICSanVariable* var = getVariable(prog,tok->token);
                int A = getIntegerVariable(prog,tok);
                tok = tok->next;
                int B = getIntegerVariable(prog,tok);
                var->ivalue = A + B;
			}else if(strcmp(tok->token,BASICSAN_OPERATOR_EQU)==0){
				tok = tok->next;
                BASICSanVariable* var = getVariable(prog,tok->token);
                char r = 0;
                if(var->variable_type==BASICSAN_TOKEN_TYPE_NUMBER){
                    int a = getIntegerVariable(prog,tok);
                    tok = tok->next;
                    int b = getIntegerVariable(prog,tok);
                    r = a==b;
                }else if(var->variable_type==BASICSAN_TOKEN_TYPE_NUMBER){
                    char* a = getStringVariable(prog,tok);
                    tok = tok->next;
                    char* b = getStringVariable(prog,tok);
                    r = strcmp(a,b)==0;
                }else{
                    panic(prog,tok,BASICSAN_ERROR_SHLDVAR);
                }
                tok = tok->next;
                if(r){
                    tok = getLabel(prog,tok);
                }
			}else if(strcmp(tok->token,BASICSAN_OPERATOR_NEQ)==0){
				tok = tok->next;
                BASICSanVariable* var = getVariable(prog,tok->token);
                char r = 0;
                if(var->variable_type==BASICSAN_TOKEN_TYPE_NUMBER){
                    int a = getIntegerVariable(prog,tok);
                    tok = tok->next;
                    int b = getIntegerVariable(prog,tok);
                    r = a==b;
                }else if(var->variable_type==BASICSAN_TOKEN_TYPE_NUMBER){
                    char* a = getStringVariable(prog,tok);
                    tok = tok->next;
                    char* b = getStringVariable(prog,tok);
                    r = strcmp(a,b)==0;
                }else{
                    panic(prog,tok,BASICSAN_ERROR_SHLDVAR);
                }
                tok = tok->next;
                if(!r){
                    tok = getLabel(prog,tok);
                }
			}else{
				panic(prog,tok,BASICSAN_ERROR_INVINS);
				return;
			}
		}
		tok = tok->next;
	}
}
