#include "shell.h"

int main() {
    char* cmdline;
    char** arglist;

    // Enable Readline completion (default)
    rl_bind_key('\t', rl_complete);

    while ((cmdline = readline(PROMPT)) != NULL) {

        // Skip empty commands
        if (cmdline[0] == '\0') {
            free(cmdline);
            continue;
        }

        // Add to Readline history
        add_history(cmdline);

        // Handle "!n" re-execution
        if (cmdline[0] == '!' && strlen(cmdline) > 1) {
            int n = atoi(cmdline + 1);
            HIST_ENTRY **hist_list = history_list();
            if (hist_list && n >= 1 && n <= history_length) {
                free(cmdline);
                cmdline = strdup(hist_list[n - 1]->line);
                printf("Re-executing: %s\n", cmdline);
            } else {
                printf("No such command in history.\n");
                free(cmdline);
                continue;
            }
        }

        // Tokenize command
        if ((arglist = tokenize(cmdline)) != NULL) {
            // Check built-in commands first
            if (!handle_builtin(arglist)) {
                // Execute external command
                execute(arglist);
            }

            // Free tokenized memory
            for (int i = 0; arglist[i] != NULL; i++)
                free(arglist[i]);
            free(arglist);
        }

        free(cmdline);
    }

    printf("\nShell exited.\n");
    return 0;
}
