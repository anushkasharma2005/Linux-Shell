/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef SEQ_EXECUTION_H
#define SEQ_EXECUTION_H

#include "headers.h"

// Structure to represent a single command in a sequence
typedef struct {
    char **argv;        // Command and its arguments
    int argc;           // Number of arguments
    char *raw_cmd;      // Raw command string for logging
    char *cmd_copy;     // Copy of command string that argv points into
} sequential_cmd_t;

// Structure to represent a sequence of commands
typedef struct {
    sequential_cmd_t *commands;  // Array of commands
    int count;                   // Number of commands in sequence
    int capacity;                // Current capacity of commands array
} cmd_sequence_t;

// Function declarations
bool parse_sequential_commands(const char *input, cmd_sequence_t *sequence);
void execute_sequential_commands(cmd_sequence_t *sequence);
void free_cmd_sequence(cmd_sequence_t *sequence);
void init_cmd_sequence(cmd_sequence_t *sequence);
bool add_command_to_sequence(cmd_sequence_t *sequence, const char *cmd_str);

// Helper function to check if input contains sequential commands
bool has_sequential_commands(const char *input);

#endif /* SEQ_EXECUTION_H */
