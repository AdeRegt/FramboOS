#include "basicsan.h"

char getNextBasicByte(BASICSanProgram* prog){
	if(prog->instructionpointer>=prog->maxinstructionsize){
		return 0;
	}
	return ((char*)prog->buffer)[prog->instructionpointer++];
}