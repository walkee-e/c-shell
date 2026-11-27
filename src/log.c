#include "log.h"

static char *history_path;

int initialize_history(void)
{
    const char *override = getenv("C_SHELL_HISTORY");
    const char *home = getenv("HOME");
    if (override && *override)
        history_path = strdup(override);
    else if (home && *home) {
        history_path = malloc(strlen(home) + sizeof("/.c-shell_history"));
        sprintf(history_path, "%s/.c-shell_history", home);
    } else
        history_path = strdup(".c-shell_history");
    FILE *file = fopen(history_path, "a");
    if (!file) {
        perror(history_path);
        free(history_path);
        history_path = NULL;
        return -1;
    }
    fclose(file);
    return 0;
}

void free_history(void)
{
    free(history_path);
    history_path = NULL;
}

static int read_history(char *entries[LOGLIMIT])
{
    if (!history_path)
        return 0;
    FILE *file = fopen(history_path, "r");
    if (!file)
        return 0;
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int count = 0;
    while ((length = getline(&line, &capacity, file)) >= 0) {
        if (length && line[length - 1] == '\n')
            line[--length] = '\0';
        if (!length)
            continue;
        if (count == LOGLIMIT) {
            free(entries[0]);
            memmove(entries, entries + 1, (LOGLIMIT - 1) * sizeof(*entries));
            count--;
        }
        entries[count++] = strdup(line);
    }
    free(line);
    fclose(file);
    return count;
}

void purge(void)
{
    if (!history_path)
        return;
    FILE *file = fopen(history_path, "w");
    if (file)
        fclose(file);
    else
        perror(history_path);
}

char *execute(int index)
{
    char *entries[LOGLIMIT];
    int count = read_history(entries);
    char *result = NULL;
    if (index >= 1 && index <= count)
        result = strdup(entries[count - index]);
    else
        fprintf(stderr, "Index out of range.\n");
    for (int i = 0; i < count; i++)
        free(entries[i]);
    return result;
}

void display(void)
{
    char *entries[LOGLIMIT];
    int count = read_history(entries);
    for (int i = 0; i < count; i++) {
        puts(entries[i]);
        free(entries[i]);
    }
}

void update(char *command)
{
    if (!history_path || !*command)
        return;
    char *entries[LOGLIMIT];
    int count = read_history(entries);
    if (!count || strcmp(entries[count - 1], command)) {
        if (count == LOGLIMIT) {
            free(entries[0]);
            memmove(entries, entries + 1, (LOGLIMIT - 1) * sizeof(*entries));
            count--;
        }
        entries[count++] = strdup(command);
    }
    FILE *file = fopen(history_path, "w");
    if (!file)
        perror(history_path);
    for (int i = 0; i < count; i++) {
        if (file)
            fprintf(file, "%s\n", entries[i]);
        free(entries[i]);
    }
    if (file)
        fclose(file);
}
