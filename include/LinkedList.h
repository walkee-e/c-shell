#ifndef C_SHELL_LINKEDLIST_H
#define C_SHELL_LINKEDLIST_H

#include<stdio.h>
#include<stdlib.h>
#include<string.h>

typedef struct LinkedList* NodePtr;
typedef struct LListPtr* LinkedListPtr;
typedef struct ParsedData* ParsedDataPtr;
typedef char* valtype;
typedef struct ProcessInfo* ProcessList;

struct ParsedData {
    LinkedListPtr flags;
    LinkedListPtr arguments;
    LinkedListPtr words; /* Original argument order for execvp. */
    int background;
    ParsedDataPtr Next;
    char * TrueInput;
    char * FullInput;
    int InputRedirect;
    int OutputRedirect;
    int OutputAppend;
    int PipeIn;
    int PipeOut;
    int PipeInError;
    LinkedListPtr OutputFile;
    LinkedListPtr InputFile;
};

struct ProcessInfo {
    char* CommandName;
    int p_id;
    ProcessList Next;
};

typedef struct Returnfunction {
    char* oldCommand;
    ProcessList NewProcessList;
} ExtremelySpecificStruct;

struct LinkedList {
    valtype val;
    NodePtr NextNode;
    NodePtr PrevNode;
};

struct LListPtr {
    NodePtr StartNode;
    NodePtr EndNode;
};

ParsedDataPtr CreateEmptyParsedData(void);

ParsedDataPtr MakeNewParseNode(ParsedDataPtr mypd);

void FreeParsedData(ParsedDataPtr mypd);

ProcessList CreateEmptyProcessList(void);

ProcessList AddProcess(ProcessList LastProcess, int p_id, char* CommandName);

void FreeProcessList(ProcessList FirstProcess);

LinkedListPtr CreateEmptyList(void);

NodePtr MakeNode(NodePtr LastNode, valtype val);

void PrintList(LinkedListPtr L); //for strings

void FreeList(LinkedListPtr L);

NodePtr DelNode(NodePtr FirstNode, int index);

int Len(LinkedListPtr L);

#endif
