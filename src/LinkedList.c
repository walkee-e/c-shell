#include "LinkedList.h"

ParsedDataPtr CreateEmptyParsedData(void)
{
    ParsedDataPtr mypd = malloc(sizeof(struct ParsedData));
    mypd->arguments=CreateEmptyList();
    mypd->flags=CreateEmptyList();
    mypd->words=CreateEmptyList();
    mypd->background=0;
    mypd->Next = NULL;
    mypd->TrueInput = NULL;
    mypd->FullInput = NULL;
    mypd->InputFile = CreateEmptyList();
    mypd->InputRedirect = 0;
    mypd->OutputAppend = 0;
    mypd->OutputFile = CreateEmptyList();
    mypd->OutputRedirect = 0;
    mypd->PipeIn = 0;
    mypd->PipeOut = 0;
    mypd->PipeInError = 0;
    return mypd;
}

ParsedDataPtr MakeNewParseNode(ParsedDataPtr mypd)
{
    mypd->Next = CreateEmptyParsedData();
    return mypd->Next;
}

void FreeParsedData(ParsedDataPtr mypd)
{
    if(mypd->Next)
        FreeParsedData(mypd->Next);
    FreeList(mypd->flags);
    FreeList(mypd->arguments);
    FreeList(mypd->words);
    if(mypd->TrueInput)
        free(mypd->TrueInput);
    if(mypd->FullInput)
        free(mypd->FullInput);
    FreeList(mypd->InputFile);
    FreeList(mypd->OutputFile);
    free(mypd);
}

ProcessList CreateEmptyProcessList(void)
{
    ProcessList Processes = malloc(sizeof(struct ProcessInfo));
    Processes->Next=NULL;
    Processes->CommandName=NULL;
    Processes->p_id=0;
    return Processes;
}

ProcessList AddProcess(ProcessList FirstProcess, int p_id, char* CommandName)
{
    ProcessList NewProcess = malloc(sizeof(struct ProcessInfo));
    NewProcess->p_id = p_id;
    NewProcess->CommandName = calloc(strlen(CommandName)+2,sizeof(char));
    strcpy(NewProcess->CommandName,CommandName);
    if(!FirstProcess->Next)
    {
        NewProcess->Next = NULL;
        FirstProcess->Next = NewProcess;
    }
    else
    {
        ProcessList curprocess = FirstProcess;
        while (curprocess->Next)
        {
            if(strcmp(NewProcess->CommandName,curprocess->Next->CommandName)<0)
            {
                NewProcess->Next = curprocess->Next;
                curprocess->Next = NewProcess;
                break;
            }
            curprocess=curprocess->Next;
        }
        if(!curprocess->Next)
        {
            NewProcess->Next = NULL;
            curprocess->Next = NewProcess;
        }
    }
    return FirstProcess;
}

void FreeProcessList(ProcessList FirstProcess)
{
    if(FirstProcess->Next)
        FreeProcessList(FirstProcess->Next);
    free(FirstProcess->CommandName);
    free(FirstProcess);
}

LinkedListPtr CreateEmptyList(void)
{
    LinkedListPtr MyList = malloc(sizeof(struct LListPtr));
    NodePtr L = malloc(sizeof(struct LinkedList));
    L->val=NULL;
    L->NextNode=NULL;
    L->PrevNode=NULL;
    MyList->StartNode=L;
    MyList->EndNode=L;
    return MyList;
}

NodePtr MakeNode(NodePtr LastNode, valtype val)
{
    NodePtr L = malloc(sizeof(struct LinkedList));
    L->val = malloc(sizeof(char)*(strlen(val)+2));
    strcpy(L->val,val);
    L->PrevNode = LastNode;
    L->NextNode = NULL;
    LastNode->NextNode = L;
    return L;
}

void PrintList(LinkedListPtr L) //for strings
{
    NodePtr FirstNode = L->StartNode;
    if (!FirstNode->NextNode)
        return;
    FirstNode = FirstNode->NextNode;
    while (FirstNode->NextNode)
    {
        printf("%s\n",FirstNode->val);
        FirstNode=FirstNode->NextNode;
    }
    printf("%s\n",FirstNode->val);
}

void FreeList(LinkedListPtr L)
{
    while(L->EndNode!=L->StartNode)
    {
        L->EndNode=L->EndNode->PrevNode;
        free(L->EndNode->NextNode->val);
        free(L->EndNode->NextNode);
    }
    free(L->StartNode);
    free(L);
}

NodePtr DelNode(NodePtr FirstNode, int index)
{
    int curindex = 1;
    NodePtr curnode = FirstNode->NextNode;
    while(curnode)
    {
        if(curindex==index)
        {
            curnode->PrevNode->NextNode = curnode->NextNode;
            if(curnode->NextNode)
                curnode->NextNode->PrevNode = curnode->PrevNode;
            free(curnode->val);
            free(curnode);
            return FirstNode;
        }
        curindex++;
        curnode=curnode->NextNode;
    }
    return FirstNode;
}

int Len(LinkedListPtr L)
{
    int length = 0;
    NodePtr curnode = L->StartNode->NextNode;
    while(curnode)
    {
        length++;
        curnode=curnode->NextNode;
    }
    return length;
}

// int main()
// {
//     LinkedListPtr MyList = CreateEmptyList();
//     MyList->EndNode=MakeNode(MyList->EndNode,"yes");
//     MyList->EndNode=MakeNode(MyList->EndNode,"no");
//     MyList->EndNode=MakeNode(MyList->EndNode,"maybe");
//     PrintList(MyList);
//     FreeList(MyList);
// }
