#include "base.h"

char* ParentPath(char* Path, char* HomeDir)
{
    int i;
    int len = strlen(Path);

    for(i=len-1;i>=0;i--)
        if(Path[i]=='/')
            break;

    if(i<0 && Path[0]!='~')
        return Path;

    if(i<0 && Path[0]=='~')
        return ParentPath(HomeDir,HomeDir);

    if(i==0)
        i++;

    char* NewPath = malloc(sizeof(char)*(i+2));
    for(int j=0; j<i; j++)
        NewPath[j] = Path[j];
    NewPath[i]='\0';

    return NewPath;
}

char* HomeDirReplace(char* Path, char* HomeDir)
{
    int len = strlen(Path);
    int Homelen = strlen(HomeDir);
    if(len==1)
    {
        char* newpath = calloc(Homelen+2,sizeof(char));
        strcpy(newpath,HomeDir);
        return newpath;
    }
    char * newpath = malloc(sizeof(char)*(len+Homelen+1));
    strcpy(newpath,HomeDir);
    for(int i=0;i<len;i++)
        newpath[i+Homelen] = Path[i+1];
    newpath[len+Homelen] = '\0';
    return newpath;
}

int NumDigits(int a)
{
    int size=0;
    while(a)
    {
        size++;
        a=a/10;
    }
    return size;
}

int prefix_check(char* str1, char*str2, int len1, int len2)
{
    if(len1>len2)
        return 0;
    for(int i=0;i<len1;i++)
        if(str1[i]!=str2[i])
        return 0;
    return 1;
}

char* strippath(char* filepath)
{
    int lastslash=0;
    int pathlen = strlen(filepath);
    for(int i=0;i<pathlen;i++)
        if(filepath[i]=='/')
            lastslash = i;

    char* newpath = malloc(sizeof(char)*(pathlen-lastslash+1));
    if(lastslash==pathlen)
        return "";

    for(int i=lastslash+1;i<pathlen;i++)
        newpath[i-lastslash-1]=filepath[i];
    newpath[pathlen-lastslash-1]='\0';
    return newpath;
}

char* replaceprefix(char* startingpoint, char* filepath)
{
    int startinglen = strlen(startingpoint);
    int addresslen = strlen(filepath);
    if(filepath[startinglen]=='/')
        startinglen++;
    char * newaddress = malloc(sizeof(char)*(addresslen-startinglen+4));
    newaddress[0]='.';
    newaddress[1]='/';
    for(int i=2;i<addresslen-startinglen+2;i++)
        newaddress[i]=filepath[i+startinglen-2];
    newaddress[addresslen-startinglen+2]='\0';
    return newaddress;
}

char* reverseHomeDirReplace(char* HomeDir, char* filepath)
{
    int Homedirlen = strlen(HomeDir);
    int addresslen = strlen(filepath);
    if(!prefix_check(HomeDir,filepath,Homedirlen,addresslen))
    {
        char* newaddress = calloc(addresslen+2,sizeof(char));
        strcpy(newaddress,filepath);
        return newaddress;
    }

    if(filepath[Homedirlen]=='/')
        Homedirlen++;
    char * newaddress = malloc(sizeof(char)*(addresslen-Homedirlen+4));
    newaddress[0]='~';
    newaddress[1]='/';
    for(int i=2;i<addresslen-Homedirlen+2;i++)
        newaddress[i]=filepath[i+Homedirlen-2];
    newaddress[addresslen-Homedirlen+2]='\0';
    return newaddress;
}

char* extension_strip(char* filename)
{
    int dotindex=0;
    int addresslen= strlen(filename);
    for(int i=0;i<addresslen;i++)
        if(filename[i]=='.')
            dotindex=i;

    if(dotindex==0)
        dotindex=addresslen;

    char* newname = malloc(sizeof(char)*(dotindex+2));
    for(int i=0;i<dotindex;i++)
        newname[i]=filename[i];
    newname[dotindex]='\0';
    return newname;
}

ProcessList PrintFinishedProcess(ProcessList FirstProcess)
{
    ProcessList curprocess = FirstProcess->Next;
    ProcessList prevprocess = FirstProcess;
    while (curprocess)
    {
        int status = 0;
        pid_t result = waitpid(curprocess->p_id,&status,WNOHANG);
        if(result == 0 || (result < 0 && errno == EINTR))
        {
            prevprocess = curprocess;
            curprocess = curprocess->Next;
        }
        else
        {
            if(result > 0 && WIFEXITED(status))
                printf("%s exited normally(%d)\n",curprocess->CommandName,curprocess->p_id);
            else
                printf(RED "%s exited abnormally(%d)\n" RESET,curprocess->CommandName,curprocess->p_id);

            prevprocess->Next = curprocess->Next;
            free(curprocess->CommandName);
            free(curprocess);
            curprocess = prevprocess->Next;
        }
    }
    return prevprocess;
}

ExtremelySpecificStruct * FindProcessByPID(ProcessList FirstProcess, int p_id)
{
    ProcessList curnode = FirstProcess;
    ProcessList PrevNode = curnode;
    ExtremelySpecificStruct* mystruct = malloc(sizeof(ExtremelySpecificStruct));
    while (curnode)
    {
        if (curnode->p_id==p_id)
        {
            char* procname = calloc(strlen(curnode->CommandName)+2,sizeof(char));
            if(curnode==PrevNode)
                FirstProcess = FirstProcess->Next;
            else
                PrevNode->Next = curnode->Next;
            strcpy(procname,curnode->CommandName);
            free(curnode->CommandName);
            free(curnode);
            mystruct->oldCommand = procname;
            mystruct->NewProcessList = FirstProcess;
            return mystruct;
        }
        if(PrevNode!=curnode)
            PrevNode=PrevNode->Next;
        curnode=curnode->Next;
    }
    mystruct->oldCommand = NULL;
    mystruct->NewProcessList = FirstProcess;
    printf(RED"No such process found\n"RESET);
    return mystruct;
}
