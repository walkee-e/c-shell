#ifndef C_SHELL_SEEK_H
#define C_SHELL_SEEK_H

#include "base.h"
# include <dirent.h>
# include <sys/stat.h>
# include <grp.h>

// static int print_seek(const char* filepath, const struct stat* sb, int typeflag, struct FTW* ftwbuf);

void seek(char* target, LinkedListPtr flags, char* startingpoint, char* PrevPath, char* HomeDir);

#endif
