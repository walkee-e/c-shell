#include "reveal.h"

void longlist(struct stat sb,int linksize, int uid_size, int gid_size, int size_size)
{
    printf((sb.st_mode & S_IFDIR) ? "d" : "-");
    printf((sb.st_mode & S_IRUSR) ? "r" : "-");
    printf((sb.st_mode & S_IWUSR) ? "w" : "-");
    printf((sb.st_mode & S_IXUSR) ? "x" : "-");
    printf((sb.st_mode & S_IRGRP) ? "r" : "-");
    printf((sb.st_mode & S_IWGRP) ? "w" : "-");
    printf((sb.st_mode & S_IXGRP) ? "x" : "-");
    printf((sb.st_mode & S_IROTH) ? "r" : "-");
    printf((sb.st_mode & S_IWOTH) ? "w" : "-");
    printf((sb.st_mode & S_IXOTH) ? "x" : "-");
    struct group* mygroup = getgrgid(sb.st_gid);
    struct passwd* mypasswd = getpwuid(sb.st_uid);
    struct tm* modifytime = localtime(&sb.st_mtime); // double check if this time should be different
    char* timebuffer = malloc(sizeof(char)*150);
    if (time(NULL)-sb.st_mtime <= 15778476)
        strftime(timebuffer, 150, "%b %d %H:%M", modifytime);
    else
        strftime(timebuffer, 150, "%b %d %Y", modifytime);
    printf(" %-*lu %-*s %-*s %-*lld %s ",linksize,(unsigned long)sb.st_nlink,uid_size,mypasswd ? mypasswd->pw_name : "?",gid_size,mygroup ? mygroup->gr_name : "?",size_size,(long long)sb.st_size, timebuffer);
    free(timebuffer);
}

void RevealFile(int a, int l, char* Dir, char* HomeDir)
{
    (void)a;
    struct stat sb;
    int addresslen = strlen(Dir);
    char* pageaddress;
    if(Dir[0]!='/')
    {
        pageaddress = malloc(sizeof(char)*(addresslen+4));
        pageaddress[0]='.';
        pageaddress[1]='/';
        pageaddress[2]='\0';
        strcat(pageaddress, Dir);
        pageaddress[addresslen+2]='\0';
    }
    else if(Dir[0]=='~')
        pageaddress = HomeDirReplace(Dir,HomeDir);

    else
    {
        pageaddress = malloc(sizeof(char)*(addresslen+1));
        strcpy(pageaddress,Dir);
        pageaddress[addresslen]='\0';
    }
    int success = stat(pageaddress,&sb);
    free(pageaddress);
    if(success==-1)
    {
        printf(RED "%s: No such file or directory\n" RESET,Dir);
        return;
    }
    if(l)
        longlist(sb,NumDigits(sb.st_nlink),strlen(getpwuid(sb.st_uid)->pw_name),strlen(getgrgid(sb.st_gid)->gr_name),NumDigits(sb.st_size));

    if (sb.st_mode & S_IFDIR)
        printf(BLUE "%s\n" RESET, Dir);
    else if ((sb.st_mode & S_IXUSR))
        printf(GREEN "%s\n" RESET, Dir);
    else
        printf("%s\n", Dir);
}

void Reveal(LinkedListPtr flags, char* Dir, char* PrevPath, char* HomeDir)
{
    int Dirflag = 0;
    if (!Dir)
    {
        Dir = calloc(1024,sizeof(char));
        getcwd(Dir,1024);
        Dirflag=1;
    }
    else if (!strcmp(Dir,"-"))
    {
        if(!PrevPath)
        {
            printf(RED "No previous directory\n" RESET);
            return;
        }
        Dir = malloc(sizeof(char)*(strlen(PrevPath)+2));
        strcpy(Dir,PrevPath);
        Dirflag=1;
    }
    else if (Dir[0] == '~')
    {
        Dir = HomeDirReplace(Dir, HomeDir);
        Dirflag=1;
    }

    int addresslen = strlen(Dir);
    int a = 0;
    int l = 0;
    int len;
    NodePtr curnode = flags->StartNode->NextNode;
    while (curnode)
    {
        len = strlen(curnode->val);
        for(int i=0;i<len;i++)
        {
            if(curnode->val[i]=='-' && i==0)
                continue;
            else if(curnode->val[i]=='a')
                a=1;
            else if(curnode->val[i]=='l')
                l=1;
            else
            {
                printf(RED "%c is not a valid flag\n" RESET,curnode->val[i]);
                if(Dirflag)
                    free(Dir);
                return;
            }
        }
        curnode = curnode->NextNode;
    }

    struct dirent** namelist;
    int n;
    struct stat sb;
    n = scandir(Dir, &namelist, NULL, alphasort);
    if(n==-1)
    {
        RevealFile(a,l,Dir,HomeDir);
        if(Dirflag) free(Dir);
        return;
    }
    int m = n;
    int passwdlen,grplen,linksize=0,uid_size=0,gid_size=0,size_size=0, total=0;
    if(l)
    {
        while(m--)
        {
            if(!a)
                if(namelist[m]->d_name[0]=='.')
                    continue;

            char * pageaddress = malloc(sizeof(char)*(addresslen+strlen(namelist[m]->d_name)+3));
            strcpy(pageaddress,Dir);
            pageaddress[addresslen] = '/';
            pageaddress[addresslen+1] = '\0';
            strcat(pageaddress, namelist[m]->d_name);
            stat(pageaddress,&sb);
            free(pageaddress);
            total+=sb.st_blocks;
            if(linksize<NumDigits(sb.st_nlink))
                linksize=NumDigits(sb.st_nlink);

            struct passwd* mypasswd = getpwuid(sb.st_uid);
            struct group* mygroup = getgrgid(sb.st_gid);
            passwdlen = mypasswd ? (int)strlen(mypasswd->pw_name) : 1;
            grplen = mygroup ? (int)strlen(mygroup->gr_name) : 1;

            if(uid_size<passwdlen)
                uid_size=passwdlen;

            if(gid_size<grplen)
                gid_size=grplen;

            if(size_size<NumDigits(sb.st_size))
                size_size=NumDigits(sb.st_size);
        }
        total/=2;
        printf("total %d\n",total);
    }
    int curindex = 0;
    while(curindex<n)
    {
        if(!a)
        {
            if(namelist[curindex]->d_name[0]=='.')
            {
                free(namelist[curindex]);
                curindex++;
                continue;
            }
        }
        char * pageaddress = malloc(sizeof(char)*(addresslen+strlen(namelist[curindex]->d_name)+3));
        strcpy(pageaddress,Dir);
        pageaddress[addresslen] = '/';
        pageaddress[addresslen+1] = '\0';
        strcat(pageaddress, namelist[curindex]->d_name);
        stat(pageaddress,&sb);
        free(pageaddress);
        if(l)
            longlist(sb,linksize,uid_size,gid_size,size_size);

        if (sb.st_mode & S_IFDIR)
            printf(BLUE "%s\n" RESET, namelist[curindex]->d_name);
        else if ((sb.st_mode & S_IXUSR))
            printf(GREEN "%s\n" RESET, namelist[curindex]->d_name);
        else
            printf("%s\n", namelist[curindex]->d_name);
        free(namelist[curindex]);
        curindex++;
    }
    free(namelist);
    if(Dirflag)
        free(Dir);
}
