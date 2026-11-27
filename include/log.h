#ifndef C_SHELL_LOG_H
#define C_SHELL_LOG_H

#include "base.h"

int initialize_history(void);
void free_history(void);
# define LOGLIMIT 15

void purge(void);

char* execute(int index);

void display(void);

void update(char* command);

#endif
