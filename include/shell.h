#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <readline/readline.h>
#include <readline/history.h>

#define PROMPT "myshell> "


typedef struct {
    char **args;      
    char *infile;     
    char *outfile;    
    int append;       
} command_t;



void start_shell();


int handle_builtin(char **args);
void print_help();

command_t *parse_pipeline(const char *line, int *num_cmds);
void free_commands(command_t *cmds, int n);

#endif 
