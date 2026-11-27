#include "syscall.h"

char *LastCommand = NULL;
int LastCommandSeconds = 0;
extern int InPipeline;

void ResetChildSignals(void)
{
    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    signal(SIGTTIN, SIG_DFL);
    signal(SIGTTOU, SIG_DFL);
    signal(SIGPIPE, SIG_DFL);
}

ProcessList WaitForeground(pid_t pid, char *command, ProcessList jobs)
{
    int status;
    time_t start = time(NULL);
    if (isatty(STDIN_FILENO))
        tcsetpgrp(STDIN_FILENO, pid);
    for (;;) {
        pid_t result = waitpid(-pid, &status, WUNTRACED);
        if (result < 0) {
            if (errno == EINTR) {
                if (CtrlCflag) kill(-pid, SIGINT);
                if (CtrlZflag) kill(-pid, SIGTSTP);
                continue;
            }
            break;
        }
        if (WIFSTOPPED(status)) {
            kill(-pid, SIGSTOP);
            jobs = AddProcess(jobs, pid, command);
            break;
        }
    }
    if (isatty(STDIN_FILENO))
        tcsetpgrp(STDIN_FILENO, getpgrp());
    CtrlCflag = CtrlZflag = 0;
    time_t elapsed = time(NULL) - start;
    if (elapsed > 2) {
        free(LastCommand);
        LastCommand = strdup(command);
        LastCommandSeconds = (int)elapsed;
    }
    return jobs;
}

ProcessList ExecuteCall(ParsedDataPtr command, ProcessList jobs)
{
    int length = Len(command->words);
    char **args = calloc((size_t)length + 1, sizeof(*args));
    int i = 0;
    for (NodePtr word = command->words->StartNode->NextNode; word; word = word->NextNode)
        args[i++] = word->val;

    if (InPipeline) {
        execvp(args[0], args);
        perror(args[0]);
        free(args);
        _exit(127);
    }
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        setpgid(0, 0);
        ResetChildSignals();
        execvp(args[0], args);
        perror(args[0]);
        _exit(127);
    }
    if (pid < 0)
        perror("fork");
    else {
        setpgid(pid, pid);
        if (command->background) {
            printf("%d\n", (int)pid);
            jobs = AddProcess(jobs, pid, command->TrueInput);
        } else
            jobs = WaitForeground(pid, command->TrueInput, jobs);
    }
    free(args);
    return jobs;
}
