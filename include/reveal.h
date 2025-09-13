/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef REVEAL_H
#define REVEAL_H

#include <stdbool.h>

// Function to execute the reveal command
bool execute_reveal(char **args, int argc);

// Helper function to list directory contents
bool list_directory(const char *path, bool show_hidden, bool line_format);

// Helper function to resolve path like hop
char* resolve_reveal_path(const char *arg);

#endif // REVEAL_H