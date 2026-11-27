#ifndef C_SHELL_BASE_H
#define C_SHELL_BASE_H

#include<unistd.h>
#include "LinkedList.h"
#include<sys/utsname.h>
#include<pwd.h>
#include<sys/types.h>
# include <dirent.h>
# include <sys/stat.h>
# include <grp.h>
#include<time.h>
#include <ftw.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include <limits.h>
#include <stdint.h>
#include <poll.h>
#include <errno.h>
#include <sys/socket.h>
#include <netdb.h>
#include <termios.h>
#define BLUE "\033[0;34m"
#define CYAN "\033[0;36m"
#define RESET "\033[0m"
#define GREEN "\033[0;32m"
#define RED "\033[0;31m"
extern volatile sig_atomic_t CtrlCflag;
extern volatile sig_atomic_t CtrlZflag;

char* ParentPath(char* Path, char* HomeDir);

char* HomeDirReplace(char* Path, char* HomeDir);

int NumDigits(int a);

void print_display(char* homeaddress);

int prefix_check(char* str1, char*str2, int len1, int len2);

char* strippath(char* filepath);

char* replaceprefix(char* startingpoint, char* filepath);

char* reverseHomeDirReplace(char* HomeDir, char* filepath);

char* extension_strip(char* filename);

ProcessList PrintFinishedProcess(ProcessList FirstProcess);

ExtremelySpecificStruct * FindProcessByPID(ProcessList FirstProcess, int p_id);

#endif
