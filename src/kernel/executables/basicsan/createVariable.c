#include "basicsan.h"
#include "geheugen.h"

BASICSanVariable* createVariable(char* message){
    BASICSanVariable* var = (BASICSanVariable*) alloc_page();
    var->name = message;
    return var;
}