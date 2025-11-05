#include "shell.h"

int main() {
    char* cmdline;
    char** arglist;

    while ((cmdline = read_cmd(PROMPT, stdin)) != NULL) {

        // 🔹 Handle "!n" re-execution before adding to history
        if (cmdline[0] == '!' && strlen(cmdline) > 1) {
            int n = atoi(cmdline + 1);
            char* history_cmd = get_history_command(n);
            if (history_cmd != NULL) {
                printf("Re-executing: %s\n", history_cmd);
                free(cmdline);
                cmdline = history_cmd;
            } else {
                free(cmdline);
                continue;
            }
        }

        // 🔹 Add the command to history
        add_to_history(cmdline);

        // 🔹 Tokenize and execute
        if ((arglist = tokenize(cmdline)) != NULL) {
            if (!handle_builtin(arglist)) {
                execute(arglist);
            }

            // 🔹 Free tokenized memory
            for (int i = 0; arglist[i] != NULL; i++) {
                free(arglist[i]);
            }
            free(arglist);
        }
        free(cmdline);
    }

    printf("\nShell exited.\n");
    return 0;
}
