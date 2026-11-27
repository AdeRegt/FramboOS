#include "basicsan.h"
#include "geheugen.h"

BASICSanToken* getNextBasicToken(BASICSanProgram* prog){
	char *buffer = alloc_page();
	memset(buffer,0,BASICSAN_BUFFER_SIZE);
	int uvil = 0;
	char t;
	int isspec = BASICSAN_TOKEN_TYPE_UNKNOWN;
	BASICSanToken* first = (BASICSanToken*) alloc_page();
	first->token = buffer;
	// first loop untill clear
	while(1){
		t = getNextBasicByte(prog);
		if(!t){
			break;
		}
		if(t==BASICSAN_NEWLINE){
			prog->linecount++;
		}
		if(characterCouldBeCommand(t)){
			break;
		}
	}
	first->line = prog->linecount;
	if(t){
		if(t==BASICSAN_STRING){
			isspec = BASICSAN_TOKEN_TYPE_STRING;
		}else{
			isspec = BASICSAN_TOKEN_TYPE_OTHER;
			buffer[uvil++] = t;
            if(isNumericString(buffer)){
                isspec = BASICSAN_TOKEN_TYPE_NUMBER;
            }
		}
		while(1){
			t = getNextBasicByte(prog);
			if(!t){
				break;
			}
			if(t==BASICSAN_NEWLINE){
				prog->linecount++;
			}
			if(isspec==BASICSAN_TOKEN_TYPE_STRING){
				if(t==BASICSAN_STRING){
					break;
				}
				buffer[uvil++] = t;
			}else{
				if(characterCouldBeCommand(t)){
					buffer[uvil++] = t;
				}else{
					break;
				}
			}
		}
	}
	first->tokentype = isspec;
	return first;
}
