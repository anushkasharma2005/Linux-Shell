


//////////////////////////////////////////////////  LLM GENERATED CODE  /////////////////////////////////////////////////////////////
#ifndef EXT_COMMAND_EXEC_H
#define EXT_COMMAND_EXEC_H

#include <stdbool.h>

// Structure to represent a command with potential I/O redirection
typedef struct {
    char **args;           // Command arguments (argv)
    int argc;              // Number of arguments
    char *input_file;      // Input redirection file (< file)
    char *output_file;     // Output redirection file (> file or >> file)
    bool append_output;    // True for >>, false for >
} command_t;

// Structure to represent a pipeline of commands
typedef struct {
    command_t *commands;   // Array of commands
    int count;             // Number of commands in pipeline
    bool background;       // True if should run in background (&)
} pipeline_t;

// Function to execute a single external command
bool execute_external_command(char **args, int argc);

// Function to execute a command with I/O redirection
bool execute_command_with_redirection(command_t *cmd);

// Function to execute a pipeline of commands
bool execute_pipeline(pipeline_t *pipeline);

// Function to parse and execute a command group (handles pipes and redirection)
bool execute_command_group(char *cmd_group_str, bool background);

// Helper functions
command_t* parse_command_from_string(char *cmd_str);
void free_command(command_t *cmd);
void free_pipeline(pipeline_t *pipeline);

#endif // EXT_COMMAND_EXEC_H




////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////