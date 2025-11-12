#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "shell.h"

/* Helper: trim leading/trailing whitespace */
static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    if (*s == 0) return s;
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return s;
}

/* Split line into pipeline segments (by '|'), then parse each segment for args & redirections.
   Returns dynamically allocated array of command_t (caller must free with free_commands). */
command_t *parse_pipeline(const char *line_in, int *num_cmds) {
    if (!line_in) {
        *num_cmds = 0;
        return NULL;
    }

    // Make a mutable copy
    char *line = strdup(line_in);
    if (!line) { *num_cmds = 0; return NULL; }

    // First pass: split by '|'
    int cap = 8;
    char **segments = malloc(cap * sizeof(char *));
    int segc = 0;

    char *saveptr = NULL;
    char *seg = strtok_r(line, "|", &saveptr);
    while (seg) {
        if (segc >= cap) {
            cap *= 2;
            segments = realloc(segments, cap * sizeof(char *));
        }
        segments[segc++] = strdup(trim(seg));
        seg = strtok_r(NULL, "|", &saveptr);
    }
    free(line);

    if (segc == 0) {
        free(segments);
        *num_cmds = 0;
        return NULL;
    }

    // Allocate command_t array
    command_t *cmds = calloc(segc, sizeof(command_t));
    for (int i = 0; i < segc; ++i) {
        cmds[i].args = NULL;
        cmds[i].infile = NULL;
        cmds[i].outfile = NULL;
        cmds[i].append = 0;
    }

    // For each segment, parse tokens and redirections
    for (int i = 0; i < segc; ++i) {
        char *s = segments[i];
        // Tokenize by whitespace, but handle < and > as separate tokens if adjacent
        int tcap = 8;
        char **tokens = malloc(tcap * sizeof(char *));
        int tc = 0;

        char *p = s;
        while (*p) {
            while (isspace((unsigned char)*p)) p++;
            if (*p == '\0') break;

            if (*p == '<' || *p == '>') {
                // single char token
                char op[2] = {*p, '\0'};
                tokens[tc++] = strdup(op);
                p++;
            } else {
                // normal token
                char *start = p;
                while (*p && !isspace((unsigned char)*p) && *p != '<' && *p != '>') p++;
                size_t len = p - start;
                char *tok = malloc(len + 1);
                strncpy(tok, start, len);
                tok[len] = '\0';
                tokens[tc++] = tok;
            }

            if (tc >= tcap) {
                tcap *= 2;
                tokens = realloc(tokens, tcap * sizeof(char *));
            }
        }

        // Now iterate tokens and build args, infile/outfile
        int argc_cap = 8;
        char **argv = malloc(argc_cap * sizeof(char *));
        int argc = 0;

        for (int k = 0; k < tc; ++k) {
            char *tk = tokens[k];
            if (strcmp(tk, "<") == 0) {
                // next token is filename
                if (k + 1 < tc) {
                    free(cmds[i].infile);
                    cmds[i].infile = strdup(tokens[k + 1]);
                    k++; // skip filename
                }
            } else if (strcmp(tk, ">") == 0) {
                if (k + 1 < tc) {
                    free(cmds[i].outfile);
                    cmds[i].outfile = strdup(tokens[k + 1]);
                    cmds[i].append = 0;
                    k++;
                }
            } else {
                // normal argument
                if (argc + 1 >= argc_cap) {
                    argc_cap *= 2;
                    argv = realloc(argv, argc_cap * sizeof(char *));
                }
                argv[argc++] = strdup(tk);
            }
        }

        // Null-terminate argv
        if (argc == 0) {
            free(argv);
            argv = malloc(sizeof(char*));
            argv[0] = NULL;
        } else {
            argv = realloc(argv, (argc + 1) * sizeof(char *));
            argv[argc] = NULL;
        }

        cmds[i].args = argv;

        // free tokens
        for (int k = 0; k < tc; ++k) free(tokens[k]);
        free(tokens);
        free(segments[i]);
    }

    free(segments);
    *num_cmds = segc;
    return cmds;
}

void free_commands(command_t *cmds, int n) {
    if (!cmds) return;
    for (int i = 0; i < n; ++i) {
        if (cmds[i].args) {
            for (int j = 0; cmds[i].args[j]; ++j) free(cmds[i].args[j]);
            free(cmds[i].args);
        }
        if (cmds[i].infile) free(cmds[i].infile);
        if (cmds[i].outfile) free(cmds[i].outfile);
    }
    free(cmds);
}
