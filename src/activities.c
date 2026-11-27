#include "activities.h"

void PrintActivities(ProcessList jobs)
{
    if (!jobs->Next)
        puts("No Running Processes");
    for (ProcessList job = jobs->Next; job; job = job->Next) {
        char state = 'R';
#ifdef __linux__
        char path[64], line[4096];
        snprintf(path, sizeof(path), "/proc/%d/stat", job->p_id);
        FILE *file = fopen(path, "r");
        if (!file) continue;
        if (fgets(line, sizeof(line), file)) {
            char *end = strrchr(line, ')');
            if (end && end[1] == ' ' && end[2]) state = end[2];
        }
        fclose(file);
#endif
        printf("%d : %s - %s\n", job->p_id, job->CommandName,
               state == 'T' || state == 't' ? "Stopped" : "Running");
    }
}
