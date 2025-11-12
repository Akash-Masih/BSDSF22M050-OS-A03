#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell.h"
#include "execute.h"

/* Built-ins list only used for completion in earlier features if you want */
const char *builtin_cmds[] = { "cd", "help", "exit", "history", NULL };

void print_help() {
    printf("Available commands:\n");
    printf("  cd [dir]      - change directory\n");
    printf("  help          - show this help message\n");
    printf("  exit          - exit the shell\n");
    printf("  history       - show command history\n");
    printf("Redirection: use < infile and > outfile. Pipes: cmd1 | cmd2 | cmd3\n");
}

/* Builtin handler:
   Returns:
      0 -> instruct shell to exit
      1 -> builtin handled (do not execute)
      2 -> not a builtin (execute normally)
*/
int handle_builtin(char **args) {
    if (!args || !args[0]) return 1;

    if (strcmp(args[0], "exit") == 0) {
        return 0;
    }

    if (strcmp(args[0], "cd") == 0) {
        if (!args[1]) {
            fprintf(stderr, "cd: expected argument\n");
        } else {
            if (chdir(args[1]) != 0) perror("cd");
        }
        return 1;
    }

    if (strcmp(args[0], "help") == 0) {
        print_help();
        return 1;
    }

    if (strcmp(args[0], "history") == 0) {
        HIST_ENTRY **h = history_list();
        if (h) {
            for (int i = 0; h[i]; ++i) {
                printf("%d: %s\n", i + 1, h[i]->line);
            }
        }
        return 1;
    }

    return 2;
}

/* Optional: simple completion of built-ins (keeps compatibility with feature-4) */
static char *command_generator(const char *text, int state) {
    static int list_index, len;
    const char *name;
    if (!state) { list_index = 0; len = strlen(text); }
    while ((name = builtin_cmds[list_index++])) {
        if (strncmp(name, text, len) == 0) return strdup(name);
    }
    return NULL;
}

static char **myshell_completion(const char *text, int start, int end) {
    rl_attempted_completion_over = 0;
    return rl_completion_matches(text, command_generator);
}

void start_shell() {
    char *line = NULL;
    int keep_running = 1;

    printf("Welcome to MyShell (v5: I/O redirection & pipes)\n");
    printf("Type 'help' for available commands.\n");

    /* Setup Readline completion */
    rl_attempted_completion_function = myshell_completion;

    while (keep_running) {
        line = readline(PROMPT);
        if (!line) { /* Ctrl-D */ putchar('\n'); break; }

        char *trimmed = line;
        while (*trimmed && isspace((unsigned char)*trimmed)) trimmed++;
        if (*trimmed == '\0') { free(line); continue; }

        /* add to history (readline) */
        add_history(line);

        /* parse pipeline */
        int n = 0;
        command_t *cmds = parse_pipeline(line, &n);
        if (!cmds || n == 0) {
            free_commands(cmds, n);
            free(line);
            continue;
        }

        /* If single command, check builtin first.
           We only treat builtins for single-stage pipelines.
           If builtin handled, do NOT execute external command.
        */
        if (n == 1) {
            int hb = handle_builtin(cmds[0].args);
            if (hb == 0) {
                /* exit requested */
                free_commands(cmds, n);
                free(line);
                break;
            } else if (hb == 1) {
                free_commands(cmds, n);
                free(line);
                continue;
            }
        }

        /* Execute pipeline (handles redirection inside) */
        execute_pipeline(cmds, n);

        free_commands(cmds, n);
        free(line);
    }

    printf("Shell exited.\n");
}
