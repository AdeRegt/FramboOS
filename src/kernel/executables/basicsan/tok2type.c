#include "basicsan.h"

char* tok2type(BASICSanToken *tok){
	switch(tok->tokentype){
		case BASICSAN_TOKEN_TYPE_STRING:
			return "String";
		case BASICSAN_TOKEN_TYPE_OTHER:
			return "Token";
		default:
			return "Onbekend";
	}
}