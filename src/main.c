#include "base.h"
#include "parser.h"
#include "hop.h"
#include "reveal.h"
#include "log.h"
#include "proclore.h"
#include "seek.h"
#include "syscall.h"
#include "activities.h"
#include "mysignals.h"
#include "iman.h"
#include "neonate.h"

ProcessList processes;
ProcessList firstprocess;
volatile sig_atomic_t CtrlCflag=0;
volatile sig_atomic_t CtrlZflag=0;
extern char* LastCommand;

char * InputHandling(char* homeaddress, char* input, char* PrevPath)
{
    int logflag = 0;
    int Proc_id;
    int Signal_id;
    int stdinloc;
    int stdoutloc;
    ParsedDataPtr Tokenized_list = Tokenize(input);
    ParsedDataPtr Tokenized_input = Tokenized_list;
    for(ParsedDataPtr node = Tokenized_list; node; node = node->Next)
        if(node->TrueInput && !strcmp(node->TrueInput, "log"))
            logflag = 1;

    while(Tokenized_input)
    {
        if(!InPipeline)
            processes = PrintFinishedProcess(firstprocess);
        if(Tokenized_input->PipeOut)
        {
            ParsedDataPtr last = Tokenized_input;
            while(last->PipeOut)
                last = last->Next;
            RunPipeline(Tokenized_input, last, homeaddress, PrevPath);
            Tokenized_input = last->Next;
            continue;
        }
        if(!Tokenized_input->TrueInput)
        {
            if(Tokenized_input->Next && !Tokenized_input->PipeOut)
                printf(RED"No input given\n"RESET);
            Tokenized_input = Tokenized_input->Next;
            continue;
        }
        fflush(stdout);
        stdinloc = dup(STDIN_FILENO);
        stdoutloc = dup(STDOUT_FILENO);
        if(stdinloc < 0 || stdoutloc < 0) {
            perror("dup");
            if(stdinloc >= 0) close(stdinloc);
            if(stdoutloc >= 0) close(stdoutloc);
            break;
        }
        if(Tokenized_input->InputRedirect)
        {
            NodePtr input_file = Tokenized_input->InputFile->StartNode->NextNode;
            if(!input_file)
            {
                printf(RED "No input file given\n" RESET);
                goto restore_streams;
            }
            if(input_file->NextNode)
            {
                printf(RED "Too many input files\n" RESET);
                goto restore_streams;
            }
            int fd = open(input_file->val,O_RDONLY,0644);
            if(fd==-1)
            {
                printf(RED "%s: No such file\n" RESET,input_file->val);
                goto restore_streams;
            }
            dup2(fd,0);
            close(fd);
        }
        if(Tokenized_input->OutputAppend || Tokenized_input->OutputRedirect)
        {
            NodePtr output_file = Tokenized_input->OutputFile->StartNode->NextNode;
            if(!output_file)
            {
                printf(RED "No output file given\n" RESET);
                goto restore_streams;
            }
            if(output_file->NextNode)
            {
                printf(RED "Too many output files\n" RESET);
                goto restore_streams;
            }
            int fd;
            if(Tokenized_input->OutputRedirect)
                fd = open(output_file->val,O_WRONLY | O_CREAT | O_TRUNC,0644);
            else
                fd = open(output_file->val,O_WRONLY | O_APPEND | O_CREAT,0644);
            if(fd < 0) {
                perror(output_file->val);
                goto restore_streams;
            }
            dup2(fd,1);
            close(fd);
        }
        if(!strcmp(Tokenized_input->TrueInput,"hop"))
        {
            NodePtr curnode = Tokenized_input->flags->StartNode->NextNode;
            while(curnode)
            {
                Tokenized_input->arguments->EndNode = MakeNode(Tokenized_input->arguments->EndNode,curnode->val);
                curnode=curnode->NextNode;
            }
            PrevPath = Hop(Tokenized_input->arguments,homeaddress,PrevPath);
        }

        else if(!strcmp(Tokenized_input->TrueInput,"reveal"))
        {
            NodePtr curnode = Tokenized_input->arguments->StartNode->NextNode;
            if(!curnode)
                Reveal(Tokenized_input->flags,NULL,PrevPath,homeaddress);
            else if(curnode->NextNode)
                printf(RED "Error: Reveal only accepts one argument\n" RESET);
            else
                Reveal(Tokenized_input->flags,curnode->val,PrevPath,homeaddress);
        }
        else if(!strcmp(Tokenized_input->TrueInput,"log"))
        {
            logflag = 1;
            if(Tokenized_input->flags->StartNode->NextNode)
                printf(RED "ERROR: %s is not a valid argument for log\n" RESET,Tokenized_input->flags->StartNode->NextNode->val);
            else
            {

                NodePtr curnode = Tokenized_input->arguments->StartNode->NextNode;
                if(!curnode)
                    display();
                else
                {
                    if(!strcmp(curnode->val,"purge"))
                    {
                        if(curnode->NextNode)
                            printf(RED "Error: purge does not take arguments\n" RESET);
                        else
                            purge();
                    }
                    else if(!strcmp(curnode->val,"execute"))
                    {
                        if(!curnode->NextNode)
                            printf(RED "Error: Index is required by log execute\n" RESET);
                        else
                        {
                            curnode = curnode->NextNode;
                            int executeindex = atoi(curnode->val);
                            if(curnode->NextNode)
                                printf(RED "Error: log execute only takes one argument\n" RESET);
                            else if(executeindex<=0 || executeindex>15)
                                printf(RED "Error: Index must be an integer between 1 and 15\n" RESET);
                            else
                            {
                                char * logoutput = execute(executeindex);
                                if(logoutput)
                                {
                                    PrevPath = InputHandling(homeaddress,logoutput,PrevPath);
                                    free(logoutput);
                                }
                            }

                        }
                    }
                    else
                        printf(RED "Error: %s is not a valid argument for log\n" RESET,curnode->val);
                }
            }
        }
        else if(!strcmp(Tokenized_input->TrueInput,"proclore"))
        {
            if(Tokenized_input->flags->StartNode->NextNode)
                printf(RED "Error: %s is not a valid flag for proclore\n" RESET,Tokenized_input->flags->StartNode->NextNode->val);
            else
            {
                NodePtr curnode = Tokenized_input->arguments->StartNode->NextNode;
                if(!curnode)
                    proclore(NULL,homeaddress);
                else
                {
                    Proc_id = atoi(curnode->val);
                    char* checker = calloc(strlen(curnode->val)+2,sizeof(char));
                    sprintf(checker,"%d",Proc_id);
                    if(Proc_id <= 0 || strcmp(checker,curnode->val))
                        printf(RED "Error: Proclore only takes integer arguments\n" RESET);
                    else if(curnode->NextNode)
                        printf(RED "Error: Proclore only takes one argument\n" RESET);
                    else if(Proc_id==0)
                        printf(RED "Error: Proclore only takes integer arguments\n" RESET);
                    else
                        proclore(&Proc_id,homeaddress);
                    free(checker);
                }
            }
        }
        else if(!strcmp(Tokenized_input->TrueInput,"seek"))
        {
            NodePtr curnode = Tokenized_input->arguments->StartNode->NextNode;
            if(!curnode)
                printf(RED "Error: Seek requires at least one argument\n" RESET);
            else
            {
                if (!curnode->NextNode)
                    seek(curnode->val,Tokenized_input->flags,NULL,PrevPath,homeaddress);
                else
                {
                    if(curnode->NextNode->NextNode)
                        printf(RED "Error: Too many arguments for seek\n" RESET);
                    else
                        seek(curnode->val,Tokenized_input->flags,curnode->NextNode->val,PrevPath,homeaddress);
                }
            }
        }
        else if(!strcmp(Tokenized_input->TrueInput,"activities"))
            PrintActivities(firstprocess);

        else if(!strcmp(Tokenized_input->TrueInput,"ping"))
        {
            NodePtr curargument = Tokenized_input->arguments->StartNode->NextNode;
            if(!curargument || !curargument->NextNode || curargument->NextNode->NextNode)
                printf(RED "Ping takes 2 arguments\n" RESET);
            else
            {
                int notint;
                notint=0;
                Proc_id = atoi(curargument->val);
                char* checker = calloc(strlen(curargument->val)+2,sizeof(char));
                sprintf(checker,"%d",Proc_id);
                if(strcmp(checker,curargument->val))
                {
                    printf(RED "Error: Ping only takes integer arguments\n" RESET);
                    notint=1;
                }
                free(checker);

                if(!notint)
                {
                    Signal_id = atoi(curargument->NextNode->val);
                    checker = calloc(strlen(curargument->NextNode->val)+2,sizeof(char));
                    sprintf(checker,"%d",Signal_id);
                    if(strcmp(checker,curargument->NextNode->val))
                    {
                        printf(RED "Error: Ping only takes integer arguments\n" RESET);
                        notint=1;
                    }
                    free(checker);
                }

                if(Proc_id <= 0)
                    notint = 1;
                if(notint)
                    fprintf(stderr, "ping requires a positive PID and an integer signal\n");
                if(!notint)
                {
                    int err = kill(atoi(curargument->val),atoi(curargument->NextNode->val)%32);
                    if(err==-1)
                    {
                        if(errno==EINVAL)
                            printf(RED"Invalid signal\n"RESET);
                        else if(errno==EPERM)
                            printf(RED"Invalid permissions\n"RESET);
                        else if(errno==ESRCH)
                            printf(RED"Invalid pid\n"RESET);
                    }
                }
            }
        }

        else if(!strcmp(Tokenized_input->TrueInput,"exit"))
        {
            FreeParsedData(Tokenized_list);
            free_history();
            free(homeaddress);
            free(input);
            FreeProcessList(firstprocess);
            if(PrevPath)
                free(PrevPath);
            if(LastCommand)
                free(LastCommand);
            exit(0);
        }
        else if(!strcmp(Tokenized_input->TrueInput,"fg"))
        {
            if(Tokenized_input->flags->StartNode->NextNode)
                printf(RED"fg does not support flags\n"RESET);
            else
            {
                NodePtr curnode = Tokenized_input->arguments->StartNode->NextNode;
                if(!curnode || curnode->NextNode)
                    printf(RED"fg only supports one argument\n"RESET);
                else
                {
                    int p_id = atoi(curnode->val);
                    char* checker = calloc(strlen(curnode->val)+2,sizeof(char));
                    sprintf(checker,"%d",p_id);
                    if(p_id <= 0 || strcmp(checker,curnode->val))
                        printf(RED "Error: bg only takes integer arguments\n" RESET);
                    else
                    {
                        ExtremelySpecificStruct * out = FindProcessByPID(firstprocess,p_id);
                        firstprocess = out->NewProcessList;
                        char* command = out->oldCommand;
                        if(command)
                        {
                            kill(-p_id,SIGCONT);
                            firstprocess = WaitForeground(p_id, command, firstprocess);
                        }
                        free(command);
                        free(out);
                    }
                    free(checker);
                }
            }
        }
        else if (!strcmp(Tokenized_input->TrueInput,"bg"))
        {
            if(Tokenized_input->flags->StartNode->NextNode)
                printf(RED"bg does not support flags\n"RESET);
            else
            {
                NodePtr curnode = Tokenized_input->arguments->StartNode->NextNode;
                if(!curnode || curnode->NextNode)
                    printf(RED"bg only supports one argument\n"RESET);
                else
                {
                    int p_id = atoi(curnode->val);
                    char* checker = calloc(strlen(curnode->val)+2,sizeof(char));
                    sprintf(checker,"%d",p_id);
                    if(p_id <= 0 || strcmp(checker,curnode->val))
                        printf(RED "Error: bg only takes integer arguments\n" RESET);
                    else
                        kill(-p_id,SIGCONT);
                    free(checker);
                }
            }
        }
        else if(!strcmp(Tokenized_input->TrueInput,"iMan"))
        {
            NodePtr argument = Tokenized_input->arguments->StartNode->NextNode;
            if(!argument)
                printf(RED"iMan requires an argument\n"RESET);
            else if(argument->NextNode || Tokenized_input->flags->StartNode->NextNode)
                fprintf(stderr, "iMan requires exactly one topic\n");
            else
                print_man(argument->val);
        }
        else if(!strcmp(Tokenized_input->TrueInput,"neonate"))
        {
            if(!Tokenized_input->flags->StartNode->NextNode ||
               strcmp(Tokenized_input->flags->StartNode->NextNode->val, "-n") ||
               Tokenized_input->flags->StartNode->NextNode->NextNode)
                printf(RED"Neonate requires exactly the -n flag\n"RESET);
            else
            {
                NodePtr argument = Tokenized_input->arguments->StartNode->NextNode;
                if(!argument || argument->NextNode)
                    printf(RED"Neonate requires one argument\n"RESET);
                else
                {
                    int time_arg = atoi(argument->val);
                    char* checker = calloc(strlen(argument->val)+2,sizeof(char));
                    sprintf(checker,"%d",time_arg);
                    if(time_arg <= 0 || strcmp(checker,argument->val))
                        printf(RED "Error: neonate requires a positive interval\n" RESET);
                    else
                        neonate(time_arg);
                    free(checker);
                }
            }
        }
        else
        {
            firstprocess = ExecuteCall(Tokenized_input,firstprocess);
        }
restore_streams:
        fflush(stdout);
        dup2(stdoutloc,1);
        dup2(stdinloc,0);
        close(stdoutloc);
        close(stdinloc);
        Tokenized_input = Tokenized_input->Next;
    }
    if(!logflag && !InPipeline)
        update(input);
    FreeParsedData(Tokenized_list);
    return PrevPath;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    initialize_history();
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);
    struct sigaction NewInt;
    memset(&NewInt,0,sizeof(struct sigaction));
    NewInt.sa_handler = ctrlc;
    sigfillset(&NewInt.sa_mask);
    sigaction(SIGINT,&NewInt,NULL);

    struct sigaction NewTSTP;
    memset(&NewTSTP,0,sizeof(struct sigaction));
    NewTSTP.sa_handler = ctrlz;
    sigfillset(&NewTSTP.sa_mask);
    sigaction(SIGTSTP,&NewTSTP,NULL);

    char* notgotsignal;
    int max_address_len = 1024;
    char* homeaddress=calloc(max_address_len+2,sizeof(char));
    if(!getcwd(homeaddress,max_address_len)) {
        perror("getcwd");
        free(homeaddress);
        free_history();
        return 1;
    }
    char* input = calloc(4098,sizeof(char));
    char* PrevPath = NULL;
    processes = CreateEmptyProcessList();
    firstprocess = processes;
    while(1)
    {
        if(isatty(STDIN_FILENO))
            print_display(homeaddress);
        notgotsignal = fgets(input,4096,stdin);
        if(!notgotsignal)
        {
            if(CtrlCflag || CtrlZflag)
            {
                printf("\n");
                CtrlCflag=0;
                CtrlZflag=0;
                clearerr(stdin);
                continue;
            }
            strcpy(input,"exit");
            InputHandling(homeaddress,input,PrevPath);
        }
        if(!strcmp(input,"\n"))
            continue;
        input[strcspn(input, "\n")]='\0';
        PrevPath = InputHandling(homeaddress,input,PrevPath);
    }
}
