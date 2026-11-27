#include "parser.h"

ParsedDataPtr SplitInputSection(ParsedDataPtr mypd, int SectionLen, char* Input, int StartingIndex, int mode)
{
    char * newstr = malloc(sizeof(char)*(SectionLen+2));
    for(int i=0; i<SectionLen; i++)
        newstr[i] = Input[i+StartingIndex];
    newstr[SectionLen] = '\0';
    if(!mode)
    {
        mypd->words->EndNode = MakeNode(mypd->words->EndNode, newstr);
        if(!mypd->TrueInput)
        {
            mypd->TrueInput = calloc(SectionLen+2,sizeof(char));
            strcpy(mypd->TrueInput,newstr);
        }
        else if (newstr[0]=='-' && strcmp(newstr,"-"))
            mypd->flags->EndNode = MakeNode(mypd->flags->EndNode,newstr);
        else
            mypd->arguments->EndNode = MakeNode(mypd->arguments->EndNode,newstr);
    }
    else if(mode==1)
        mypd->InputFile->EndNode = MakeNode(mypd->InputFile->EndNode,newstr);

    else if(mode==2)
        mypd->OutputFile->EndNode = MakeNode(mypd->OutputFile->EndNode,newstr);

    free(newstr);
    return mypd;
}

ParsedDataPtr SaveFullCommand(ParsedDataPtr mypd, int SectionLen, char* input, int StartingIndex)
{
    mypd->FullInput = calloc((SectionLen+2),sizeof(char));
    for(int i=0; i<SectionLen; i++)
        mypd->FullInput[i] = input[i+StartingIndex];
    return mypd;
}

ParsedDataPtr Tokenize(char* Input)
{
    int len = strlen(Input);
    int curstringlen = 0;
    int StartingIndex = 0;
    int commandStartindex = 0;
    int commandlen = 0;
    int mode = 0;
    int error = 0;
    ParsedDataPtr mypd = CreateEmptyParsedData();
    ParsedDataPtr TokenizedInput = mypd;
    for(int index=0; index<len; index++)
    {
        // printf("%d\n",curstringlen);
        if(Input[index]==';')
        {
            if(curstringlen)
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);

            mode=0;
            TokenizedInput = SaveFullCommand(TokenizedInput, index - commandStartindex, Input, commandStartindex);
            TokenizedInput = MakeNewParseNode(TokenizedInput);
            commandStartindex = index+1;
            StartingIndex = index+1;
            curstringlen = 0;
            commandlen = 0;
        }

        else if(Input[index]=='|')
        {
            if(curstringlen)
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);


            if(!TokenizedInput->TrueInput)
                error = 1;
            mode=0;
            TokenizedInput = SaveFullCommand(TokenizedInput, index - commandStartindex, Input, commandStartindex);
            TokenizedInput->PipeOut = 1;
            TokenizedInput = MakeNewParseNode(TokenizedInput);
            if(error)
            {
                TokenizedInput->PipeInError = 1;
                error = 0;
            }
            TokenizedInput->PipeIn = 1;
            commandStartindex = index+1;
            StartingIndex = index+1;
            curstringlen = 0;
            commandlen = 0;
        }

        else if(Input[index]=='&')
        {
            if(curstringlen)
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);

            mode=0;
            TokenizedInput->background=1;
            TokenizedInput = SaveFullCommand(TokenizedInput, index - commandStartindex, Input, commandStartindex);
            TokenizedInput = MakeNewParseNode(TokenizedInput);
            commandStartindex = index+1;
            StartingIndex = index+1;
            curstringlen = 0;
            commandlen = 0;
        }

        else if(Input[index]==' ' || Input[index]=='\t')
        {
            if(curstringlen)
            {
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);
                mode = 0;
            }

            StartingIndex = index+1;
            curstringlen=0;
            commandlen++;
        }

        else if(index<len-1 && Input[index]=='>' && Input[index+1]=='>')
        {
            if(curstringlen)
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);

            mode = 2;
            TokenizedInput->OutputAppend = 1;
            StartingIndex = index+2;
            curstringlen=0;
            commandlen++;
            index++;
        }

        else if(Input[index]=='>')
        {
            if(curstringlen)
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);

            mode = 2;
            TokenizedInput->OutputRedirect = 1;
            StartingIndex = index+1;
            curstringlen=0;
            commandlen++;
        }

        else if(Input[index]=='<')
        {
            if(curstringlen)
                TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);

            mode = 1;
            TokenizedInput->InputRedirect = 1;
            StartingIndex = index+1;
            curstringlen=0;
            commandlen++;
        }

        else
        {
            commandlen++;
            curstringlen++;
        }
    }
    if(curstringlen)
        TokenizedInput = SplitInputSection(TokenizedInput,curstringlen,Input,StartingIndex,mode);
    if(commandlen)
        TokenizedInput = SaveFullCommand(TokenizedInput,len - commandStartindex,Input,commandStartindex);
    return mypd;
}
