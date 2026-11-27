#include "basicsan.h"
#include "geheugen.h"

void panic(BASICSanProgram* prog, BASICSanToken* tok,char* message){
    printk(BASICSAN_ERROR_TYPO,prog->programname,tok->line,message);
    for(;;);
}