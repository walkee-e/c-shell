#ifndef C_SHELL_SYSCALL_H
#define C_SHELL_SYSCALL_H

#include "parser.h"

ProcessList ExecuteCall(ParsedDataPtr curdata, ProcessList myprocesses);

void ResetChildSignals(void);
ProcessList WaitForeground(pid_t pid, char *command, ProcessList jobs);
void RunPipeline(ParsedDataPtr first, ParsedDataPtr last, char *home, char *previous);
extern int InPipeline;

#endif
