

#define BASICSAN_BUFFER_SIZE 200
#define BASICSAN_CALLSTACK_SIZE 100

#define BASICSAN_NEWLINE '\n'
#define BASICSAN_STRING '\"'

#define BASICSAN_TOKEN_TYPE_UNKNOWN 0
#define BASICSAN_TOKEN_TYPE_STRING 1
#define BASICSAN_TOKEN_TYPE_OTHER 2
#define BASICSAN_TOKEN_TYPE_NUMBER 3

#define BASICSAN_OPERATOR_PRINT "PRINT"
#define BASICSAN_OPERATOR_END "END"
#define BASICSAN_OPERATOR_SET "SET"
#define BASICSAN_OPERATOR_LABEL "LABEL"
#define BASICSAN_OPERATOR_ADD "ADD"
#define BASICSAN_OPERATOR_EQU "EQU"
#define BASICSAN_OPERATOR_NEQ "NEQ"

#define BASICSAN_ERROR_TYPO "PANIC! program %s at line %d: %s\n"
#define BASICSAN_ERROR_INVINS "Invalid instruction"
#define BASICSAN_ERROR_SHLDVAR "first parameter should be a variable"
#define BASICSAN_ERROR_NOLABEL "Cannot find corresponding label"
#define BASICSAN_ERROR_WRONGTY "Unexpected variable type"

typedef struct {
	char* token;
	int tokentype;
	int line;
	void *next;
}BASICSanToken;

typedef struct{
    char* name;
    int variable_type;
    int ivalue;
    char* svalue;
    void* next;
}BASICSanVariable;

typedef struct {
	char* programname;
	void* buffer;
	int instructionpointer;
	int maxinstructionsize;
	int callstack[100];
	BASICSanVariable* variable;
	BASICSanToken* token;
	int linecount;
}BASICSanProgram;

extern int linenum;

char getNextBasicByte(BASICSanProgram* prog);
char characterIsInteger(char a);
char characterCouldBeCommand(char a);
void panic(BASICSanProgram* prog, BASICSanToken* tok,char* message);
char isNumericString(char* u);
BASICSanToken* getNextBasicToken(BASICSanProgram* prog);
BASICSanProgram* createBasicProgram(char* buffer,char* name);
char* tok2type(BASICSanToken *tok);
BASICSanVariable* createVariable(char* message);
BASICSanVariable* getVariable(BASICSanProgram* prog, char* name);
char* getStringVariable(BASICSanProgram* prog, BASICSanToken* tok);
int getIntegerVariable(BASICSanProgram* prog, BASICSanToken* tok);
BASICSanToken* getLabel(BASICSanProgram* prog,BASICSanToken* tok);


void runbasic(char* code,char* path);