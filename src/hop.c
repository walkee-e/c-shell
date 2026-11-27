#include "hop.h"

char* Hop(LinkedListPtr inputs, char* HomeDirPath, char* PrevPath)
{
    NodePtr curnode = inputs->StartNode->NextNode;
    char* curpath = calloc(1026,sizeof(char));
    char* trueinput;
    getcwd(curpath,1024);
    if(!curnode)
    {
        inputs->EndNode = MakeNode(inputs->EndNode,"~");
        curnode = inputs->EndNode;
    }
    while (curnode)
    {
        if(curnode->val[0]=='~')
            trueinput = HomeDirReplace(curnode->val,HomeDirPath);
        else if(!strcmp(curnode->val,"-"))
        {
            if(!PrevPath)
            {
                printf(RED "No Previous Directory\n" RESET);
                curnode = curnode->NextNode;
                continue;
            }
            else
            {
                trueinput = calloc(strlen(PrevPath)+2,sizeof(char));
                strcpy(trueinput,PrevPath);
            }
        }
        else
        {
            trueinput = calloc(strlen(curnode->val)+2,sizeof(char));
            strcpy(trueinput,curnode->val);
        }

        int error = chdir(trueinput);
        if(error==-1)
            printf(RED "%s: No such file or directory\n" RESET,curnode->val);
        else
        {
            if(PrevPath)
            {
                PrevPath = realloc(PrevPath,strlen(curpath)+2);
                PrevPath[strlen(curpath)]='\0';
            }
            else
                PrevPath = calloc(strlen(curpath)+2,sizeof(char));
            strcpy(PrevPath,curpath);
            getcwd(curpath,1024);
            printf("%s\n",curpath);
        }
        free(trueinput);
        curnode = curnode->NextNode;
    }
    free(curpath);
    return PrevPath;
}
