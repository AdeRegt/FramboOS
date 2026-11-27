#include "basicsan.h"
#include "geheugen.h"

BASICSanProgram* createBasicProgram(char* buffer,char* name){
	BASICSanProgram* prog = (BASICSanProgram*) alloc_page();
	memset(prog,0,sizeof(BASICSanProgram));
	prog->buffer = buffer;
	prog->programname = name;
	prog->instructionpointer = 0;
	prog->maxinstructionsize = strlen(buffer);
	for(int i = 0 ; i < BASICSAN_CALLSTACK_SIZE ; i++){
		prog->callstack[i] = 0;
	}
	BASICSanToken* first = (BASICSanToken*) alloc_page();
    memset(first,0,sizeof(BASICSanToken));
	prog->token = first;
	while(1){
		BASICSanToken* to = getNextBasicToken(prog);
		first->next = to;
		if(to->tokentype==BASICSAN_TOKEN_TYPE_UNKNOWN){
			break;
		}
		first = to;
        first->next = 0;
	}
	return prog;
}