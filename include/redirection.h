/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef REDIRECTION_H
#define REDIRECTION_H

#include <stdbool.h>

// Structure to hold redirection information
typedef struct {
    char *input_file;       // Input redirection file (< file)
    char *output_file;      // Output redirection file (> file or >> file)
    bool append_output;     // True for >>, false for >
} redirection_t;

// Function to parse redirection from command arguments
// Returns the number of arguments consumed for redirection
int parse_redirection(char **args, int argc, redirection_t *redir);

// Function to apply input redirection
// Returns true on success, false on error
bool apply_input_redirection(const char *filename);

// Function to apply output redirection
// Returns true on success, false on error
bool apply_output_redirection(const char *filename, bool append);

// Function to execute a command with redirection
bool execute_command_with_redirection_new(char **args, int argc, redirection_t *redir);

// Function to execute a builtin command with redirection
bool execute_builtin_with_redirection(void (*builtin_func)(char**, int), char **args, int argc, redirection_t *redir);

// Function to clean up redirection structure
void cleanup_redirection(redirection_t *redir);

#endif // REDIRECTION_H
