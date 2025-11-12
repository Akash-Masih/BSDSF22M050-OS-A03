#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>
#include "execute.h"

/* Execute a pipeline of n commands (cmds[0] | cmds[1] | ...). 
   Returns 0 on success. Parent waits for all children. */
int execute_pipeline(command_t *cmds, int n) {
    if (n <= 0) return 0;
    if (n == 1) {
        // Single command -- fork, setup redirection, exec
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return -1; }
        if (pid == 0) {
            // Child: handle redirections
            if (cmds[0].infile) {
                int fd = open(cmds[0].infile, O_RDONLY);
                if (fd < 0) { perror("open infile"); exit(EXIT_FAILURE); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (cmds[0].outfile) {
                int fd = open(cmds[0].outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { perror("open outfile"); exit(EXIT_FAILURE); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            execvp(cmds[0].args[0], cmds[0].args);
            perror("execvp");
            exit(EXIT_FAILURE);
        } else {
            int status;
            waitpid(pid, &status, 0);
            return 0;
        }
    }

    // Multiple commands -> create pipes
    int i;
    int prev_fd = -1; // read end of previous pipe
    int pipefd[2];
    pid_t *pids = malloc(n * sizeof(pid_t));

    for (i = 0; i < n; ++i) {
        if (i < n - 1) {
            if (pipe(pipefd) < 0) { perror("pipe"); return -1; }
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            // close possible fds
            if (i < n - 1) { close(pipefd[0]); close(pipefd[1]); }
            return -1;
        }

        if (pid == 0) {
            // Child process i
            // If there is a previous pipe, dup its read end to stdin
            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
            }
            // If not last, dup write end to stdout
            if (i < n - 1) {
                dup2(pipefd[1], STDOUT_FILENO);
            }

            // Handle redirection for this command
            if (cmds[i].infile) {
                int fd = open(cmds[i].infile, O_RDONLY);
                if (fd < 0) { perror("open infile"); exit(EXIT_FAILURE); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (cmds[i].outfile) {
                int fd = open(cmds[i].outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { perror("open outfile"); exit(EXIT_FAILURE); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }

            // Close unused fds in child
            if (prev_fd != -1) close(prev_fd);
            if (i < n - 1) { close(pipefd[0]); close(pipefd[1]); }

            execvp(cmds[i].args[0], cmds[i].args);
            perror("execvp");
            exit(EXIT_FAILURE);
        } else {
            // Parent
            pids[i] = pid;
            // Close write end in parent
            if (i < n - 1) close(pipefd[1]);
            // Close previous read end if present
            if (prev_fd != -1) close(prev_fd);
            // Save current read end for next command
            if (i < n - 1) prev_fd = pipefd[0];
        }
    }

    // Parent waits for all children
    for (i = 0; i < n; ++i) {
        int status;
        waitpid(pids[i], &status, 0);
    }
    free(pids);
    return 0;
}
