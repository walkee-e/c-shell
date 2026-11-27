#include "display.h"

extern char* LastCommand;
extern int LastCommandSeconds;

void print_display(char* homeaddress)
{
    struct passwd ** mypassptr = malloc(sizeof(struct passwd *));
    *mypassptr = getpwuid(getuid());
    struct passwd * mypass = malloc(sizeof(struct passwd));
    *mypass=**mypassptr;
    struct utsname * buf = malloc(sizeof(struct utsname));
    uname(buf);
    int max_size = 1024;
    char* address = malloc(sizeof(char)*max_size);
    getcwd(address,max_size);

    int homeaddresslen = strlen(homeaddress);
    int addresslen = strlen(address);
    int flag = prefix_check(homeaddress,address,homeaddresslen,addresslen);
    if(!LastCommand)
    {
        if(!flag)
            printf("<" BLUE "%s" RESET "@%s:%s> ",mypass->pw_name,buf->nodename,address);
        else if(homeaddresslen==addresslen)
            printf("<" BLUE "%s" RESET "@%s:~> ",mypass->pw_name,buf->nodename);
        else
        {
            char* relativeaddress = malloc(sizeof(char)*(addresslen-homeaddresslen+3));
            relativeaddress[0] = '~';
            for(int i=0;i<(addresslen-homeaddresslen);i++)
                relativeaddress[i+1] = address[i+homeaddresslen];
            relativeaddress[addresslen-homeaddresslen+1]='\0';
            printf("<" BLUE "%s" RESET "@%s:%s> ",mypass->pw_name,buf->nodename,relativeaddress);
            free(relativeaddress);
        }
    }
    else
    {
        if(!flag)
            printf("<" BLUE "%s" RESET "@%s:%s %s : %ds> ",mypass->pw_name,buf->nodename,address, LastCommand,LastCommandSeconds);
        else if(homeaddresslen==addresslen)
            printf("<" BLUE "%s" RESET "@%s:~ %s : %ds> ",mypass->pw_name,buf->nodename,LastCommand,LastCommandSeconds);
        else
        {
            char* relativeaddress = malloc(sizeof(char)*(addresslen-homeaddresslen+3));
            relativeaddress[0] = '~';
            for(int i=0;i<(addresslen-homeaddresslen);i++)
                relativeaddress[i+1] = address[i+homeaddresslen];
            relativeaddress[addresslen-homeaddresslen+1]='\0';
            printf("<" BLUE "%s" RESET "@%s:%s %s : %ds> ",mypass->pw_name,buf->nodename,relativeaddress,LastCommand,LastCommandSeconds);
            free(relativeaddress);
        }
        free(LastCommand);
        LastCommand = NULL;
        LastCommandSeconds = 0;
    }
    free(mypass);
    free(mypassptr);
    free(buf);
    free(address);
}
