/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef PIPELINE_H
#define PIPELINE_H

#include <stdbool.h>
#include "redirection.h"

// Structure to represent a single command in a pipeline
typedef struct {
    char **args;                // Command arguments
    int argc;                   // Number of arguments
    redirection_t redirection;  // Input/output redirection for this command
} cmd_pipeline_command_t;

// Structure to represent a complete pipeline
typedef struct {
    cmd_pipeline_command_t *commands;   // Array of commands
    int count;                          // Number of commands in pipeline
    bool background;                    // True if pipeline should run in background
} cmd_pipeline_t;

// Function to parse a command line into a pipeline
// Returns true on success, false on syntax error
bool parse_cmd_pipeline(char *input, cmd_pipeline_t *pipeline);

// Function to execute a pipeline
// Returns true on success, false on error
bool execute_cmd_pipeline(cmd_pipeline_t *pipeline);

// Function to free pipeline memory
void free_cmd_pipeline(cmd_pipeline_t *pipeline);

// Function to print pipeline for debugging
void debug_print_cmd_pipeline(cmd_pipeline_t *pipeline);

#endif // PIPELINE_H
