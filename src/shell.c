#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "shell.h"
#include "execute.h"
#include "tokenize.h"

// Built-in command list
const char *builtin_cmds[] = {"cd", "help", "exit", "history", NULL};

// Help message
void print_help() {
    printf("Available commands:\n");
    printf("  cd [dir]      - change directory\n");
    printf("  help          - show this help message\n");
    printf("  exit          - exit the shell\n");
    printf("  history       - show command history\n");
    printf("  (Use TAB for auto-completion)\n");
}

// Handle built-in commands
int handle_builtin(char **args) {
    if (args[0] == NULL)
        return 1;

    if (strcmp(args[0], "exit") == 0)
        return 0;

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL)
            fprintf(stderr, "cd: expected argument\n");
        else if (chdir(args[1]) != 0)
            perror("cd");
        return 1;
    }

    if (strcmp(args[0], "help") == 0) {
        print_help();
        return 1;
    }

    if (strcmp(args[0], "history") == 0) {
        HIST_ENTRY **h = history_list();
        if (h)
            for (int i = 0; h[i]; i++)
                printf("%d: %s\n", i + 1, h[i]->line);
        return 1;
    }

    return 2;
}

// Tab completion
char *command_generator(const char *text, int state) {
    static int list_index, len;
    const char *name;

    if (!state) {
        list_index = 0;
        len = strlen(text);
    }

    while ((name = builtin_cmds[list_index++])) {
        if (strncmp(name, text, len) == 0)
            return strdup(name);
    }
    return NULL;
}

char **myshell_completion(const char *text, int start, int end) {
    rl_attempted_completion_over = 0;
    return rl_completion_matches(text, command_generator);
}

// Shell main loop
void start_shell() {
    char *line;
    char **args;
    int status = 1;

    printf("Welcome to MyShell\n");
    printf("Type 'help' for available commands.\n");

    rl_attempted_completion_function = myshell_completion;

    do {
        line = readline(PROMPT);
        if (!line)
            break; // Ctrl+D

        if (strlen(line) > 0)
            add_history(line);

        args = tokenize(line);
        int builtin_status = handle_builtin(args);

        if (builtin_status == 0)
            status = 0;
        else if (builtin_status == 2)
            execute(args);

        free(args);
        free(line);
    } while (status);
}
