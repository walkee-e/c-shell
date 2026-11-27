#include "syscall.h"

extern ProcessList firstprocess;
int InPipeline = 0;
char *InputHandling(char *home, char *input, char *previous);

/* Fork every stage before waiting so output can exceed the pipe buffer. */
void RunPipeline(ParsedDataPtr first, ParsedDataPtr last, char *home, char *previous)
{
    for (ParsedDataPtr stage = first; ; stage = stage->Next) {
        if (!stage->TrueInput) {
            fprintf(stderr, "Pipeline requires a command on each side of |\n");
            return;
        }
        if (!strcmp(stage->TrueInput, "log")) {
            fprintf(stderr, "log is not supported inside a pipeline\n");
            return;
        }
        if (stage == last) break;
    }
    if (last->background) {
        fprintf(stderr, "Background pipelines are not supported\n");
        return;
    }
    pid_t group = 0;
    int input = -1;
    fflush(stdout);
    for (ParsedDataPtr stage = first; ; stage = stage->Next) {
        int output[2] = {-1, -1};
        if (stage != last && pipe(output) < 0) {
            perror("pipe");
            break;
        }
        pid_t pid = fork();
        if (pid == 0) {
            setpgid(0, group ? group : 0);
            ResetChildSignals();
            if (input >= 0) {
                dup2(input, STDIN_FILENO);
                close(input);
            }
            if (stage != last) {
                dup2(output[1], STDOUT_FILENO);
                close(output[0]);
                close(output[1]);
            }
            InPipeline = 1;
            /* Tokenize only this stage, without its pipeline separator. */
            char *line = strdup(stage->FullInput);
            InputHandling(home, line, previous);
            free(line);
            fflush(stdout);
            _exit(0);
        }
        if (input >= 0) close(input);
        input = -1;
        if (stage != last) close(output[1]);
        if (pid < 0) {
            perror("fork");
            if (stage != last) close(output[0]);
            break;
        }
        if (!group) group = pid;
        setpgid(pid, group);
        if (stage == last) break;
        input = output[0];
    }
    if (input >= 0) close(input);
    if (group)
        firstprocess = WaitForeground(group, first->FullInput, firstprocess);
}
