#include "seek.h"

char* true_target=NULL;
char* current_print=NULL;
int current_print_type=0;
char* given_starting_path=NULL;
int numprints=0;
int d=0;
int f=0;

static int print_seek(const char* filepath, const struct stat* sb, int typeflag, struct FTW* ftwbuf)
{
    (void)sb;
    (void)ftwbuf;
    char* nonconstfilepath = malloc(sizeof(char)*(strlen(filepath)+2));
    strcpy(nonconstfilepath,filepath);
    nonconstfilepath[strlen(filepath)]='\0';
    char* filename=strippath(nonconstfilepath);
    char* strippedfilename = extension_strip(filename);
    // if((prefix_check(true_target,filename,strlen(true_target),strlen(filename))) && ((!d || typeflag==FTW_D) && (!f || typeflag==FTW_F)))
    if((!strcmp(true_target,filename) || !strcmp(true_target,strippedfilename)) && ((!d || typeflag==FTW_D) && (!f || typeflag==FTW_F)))
    {
        char * printaddress = replaceprefix(given_starting_path,nonconstfilepath);
        printf("%s\n",printaddress);
        free(printaddress);
        numprints++;
        if(current_print)
            free(current_print);
        current_print= malloc(sizeof(char)*(strlen(filepath)+2));
        strcpy(current_print,filepath);
        current_print_type = typeflag;
    }
    free(strippedfilename);
    free(filename);
    free(nonconstfilepath);
    return 0;
}


void seek(char* target, LinkedListPtr flags, char* startingpoint, char* PrevPath, char* HomeDir)
{
    int mallocflag = 0;
    if (startingpoint==NULL)
    {
        mallocflag = 1;
        startingpoint=malloc(sizeof(char)*3);
        startingpoint[0]='.';
        startingpoint[1]='\0';
    }
    if (!strcmp(startingpoint,"-"))
    {
        if(!PrevPath)
        {
            printf(RED "No previous directory\n" RESET);
            return;
        }
        startingpoint = malloc(sizeof(char)*(strlen(PrevPath)+2));
        strcpy(startingpoint,PrevPath);
        mallocflag = 1;
    }
    if (startingpoint[0] == '~')
    {
        startingpoint = HomeDirReplace(startingpoint, HomeDir);
        mallocflag = 1;
    }

    given_starting_path=startingpoint;
    // int addresslen = strlen(Dir);
    int e = 0;
    int len;
    NodePtr curnode = flags->StartNode->NextNode;
    while (curnode)
    {
        len = strlen(curnode->val);
        for(int i=0;i<len;i++)
        {
            if(curnode->val[i]=='-' && i==0)
                continue;
            else if(curnode->val[i]=='d')
                d=1;
            else if(curnode->val[i]=='e')
                e=1;
            else if(curnode->val[i]=='f')
                f=1;
            else
            {
                printf(RED "%c is not a valid flag\n" RESET,curnode->val[i]);
                if(mallocflag)
                    free(startingpoint);
                return;
            }
        }
        curnode = curnode->NextNode;
    }
    if(d==1 && f==1) {
        printf(RED "Invalid flags!\n" RESET);
        d=f=0;
        if(mallocflag) free(startingpoint);
        return;
    }

    true_target = target;
    // printf("%s\n",true_target);
    nftw(startingpoint,print_seek,30,0);
    if(!numprints)
        printf(RED "No matches\n" RESET);
    if (e && numprints==1)
    {
        if(current_print_type==FTW_D)
            chdir(current_print);

        if(current_print_type==FTW_F)
        {
            struct stat sb;
            stat(current_print,&sb);
            if(sb.st_mode & S_IXUSR)
            {
                char** args = malloc(sizeof(char*)*2);
                args[0]=malloc(sizeof(char)*(strlen(current_print)+1));
                strcpy(args[0],current_print);
                args[0][strlen(current_print)]='\0';
                args[1]=NULL;
                int p_id = fork();
                if(p_id == 0) {
                    execv(current_print,args);
                    perror(current_print);
                    _exit(127);
                }
                if(p_id > 0) waitpid(p_id,NULL,0);
                free(args[0]);
                free(args);
            }
            else
            {
                int fd = open(current_print,O_RDONLY,0644);
                char buf[1024];
                ssize_t count;
                if(fd < 0) perror(current_print);
                else {
                    while((count=read(fd,buf,sizeof(buf))) > 0)
                        fwrite(buf,1,(size_t)count,stdout);
                    close(fd);
                }
                printf("\n");
            }
        }
    }
    if(mallocflag)
        free(startingpoint);

    d=0;
    f=0;
    numprints=0;
    current_print_type=0;
    free(current_print);
    current_print=NULL;
    given_starting_path=NULL;
    true_target=NULL;
}
