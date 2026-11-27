#include "basicsan.h"
#include "geheugen.h"

BASICSanVariable* getVariable(BASICSanProgram* prog, char* name){
    BASICSanVariable* var = prog->variable;
    if(var){
        while(1){
            if(strcmp(name,var->name)==0){
                return var;
            }
            if(var->next){
                var = var->next;
            }else{
                BASICSanVariable *dar = createVariable(name);
                var->next = dar;
                return dar;
            }
        }
    }
    BASICSanVariable *dar = createVariable(name);
    prog->variable = dar;
    return dar;
}