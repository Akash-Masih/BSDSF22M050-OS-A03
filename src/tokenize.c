#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tokenize.h"

char **tokenize(char *line) {
    int bufsize = 64, i = 0;
    char **tokens = malloc(bufsize * sizeof(char *));
    char *token;

    if (!tokens) {
        fprintf(stderr, "tokenize: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, " \t\r\n");
    while (token != NULL) {
        tokens[i++] = token;
        if (i >= bufsize) {
            bufsize += 64;
            tokens = realloc(tokens, bufsize * sizeof(char *));
        }
        token = strtok(NULL, " \t\r\n");
    }
    tokens[i] = NULL;
    return tokens;
}
