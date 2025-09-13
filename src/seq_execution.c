/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include "seq_execution.h"

// Initialize a command sequence structure
void init_cmd_sequence(cmd_sequence_t *sequence) {
    if (!sequence) return;
    
    sequence->commands = NULL;
    sequence->count = 0;
    sequence->capacity = 0;
}

// Free memory allocated for command sequence
void free_cmd_sequence(cmd_sequence_t *sequence) {
    if (!sequence) return;
    
    for (int i = 0; i < sequence->count; i++) {
        if (sequence->commands[i].argv) {
            free(sequence->commands[i].argv);
        }
        if (sequence->commands[i].raw_cmd) {
            free(sequence->commands[i].raw_cmd);
        }
        if (sequence->commands[i].cmd_copy) {
            free(sequence->commands[i].cmd_copy);
        }
    }
    
    if (sequence->commands) {
        free(sequence->commands);
    }
    
    init_cmd_sequence(sequence);
}

// Check if input contains sequential commands (semicolon separated)
bool has_sequential_commands(const char *input) {
    if (!input) return false;
    
    // Simply check if there's any semicolon in the input
    // Even if it's at the end, it indicates sequential command intent
    return strchr(input, ';') != NULL;
}

// Add a command to the sequence
bool add_command_to_sequence(cmd_sequence_t *sequence, const char *cmd_str) {
    if (!sequence || !cmd_str) return false;
    
    // Expand capacity if needed
    if (sequence->count >= sequence->capacity) {
        int new_capacity = sequence->capacity == 0 ? 4 : sequence->capacity * 2;
        sequential_cmd_t *new_commands = realloc(sequence->commands, 
                                                sizeof(sequential_cmd_t) * new_capacity);
        if (!new_commands) return false;
        
        sequence->commands = new_commands;
        sequence->capacity = new_capacity;
    }
    
    // Parse the individual command
    char *cmd_copy = strdup(cmd_str);
    if (!cmd_copy) return false;
    
    int argc = 0;
    char **argv = split_args(cmd_copy, &argc);
    
    if (!argv || argc == 0) {
        free(cmd_copy);
        return false;
    }
    
    // Store command in sequence
    sequence->commands[sequence->count].argv = argv;
    sequence->commands[sequence->count].argc = argc;
    sequence->commands[sequence->count].raw_cmd = strdup(cmd_str);
    sequence->commands[sequence->count].cmd_copy = cmd_copy; // Store cmd_copy so we can free it later
    
    sequence->count++;
    return true;
}

// Parse sequential commands separated by semicolons
bool parse_sequential_commands(const char *input, cmd_sequence_t *sequence) {
    if (!input || !sequence) return false;
    
    init_cmd_sequence(sequence);
    
    char *input_copy = strdup(input);
    if (!input_copy) return false;
    
    char *saveptr = NULL;
    char *token = strtok_r(input_copy, ";", &saveptr);
    
    while (token) {
        // Trim leading and trailing whitespace
        while (*token && (*token == ' ' || *token == '\t')) token++;
        
        if (*token != '\0') {
            // Remove trailing whitespace
            char *end = token + strlen(token) - 1;
            while (end > token && (*end == ' ' || *end == '\t')) {
                *end = '\0';
                end--;
            }
            
            // Only add non-empty commands
            if (*token != '\0') {
                if (!add_command_to_sequence(sequence, token)) {
                    free(input_copy);
                    free_cmd_sequence(sequence);
                    return false;
                }
            }
        }
        
        token = strtok_r(NULL, ";", &saveptr);
    }
    
    free(input_copy);
    return sequence->count > 0;
}

// Execute a single command from the sequence
static void execute_single_sequential_command(sequential_cmd_t *cmd) {
    if (!cmd || !cmd->argv || cmd->argc == 0) return;
    
    // Parse redirection first for all commands
    redirection_t redir;
    int consumed = parse_redirection(cmd->argv, cmd->argc, &redir);
    int new_argc = cmd->argc - consumed;
    
    // Handle exit command
    if (strcmp(cmd->argv[0], "exit") == 0) {
        cleanup_redirection(&redir);
        cleanup_hop();
        cleanup_log();
        exit(0);
    }
    
    // Handle built-in commands
    if (strcmp(cmd->argv[0], "hop") == 0) {
        execute_hop(cmd->argv, new_argc);
        cleanup_redirection(&redir);
        return;
    }
    
    if (strcmp(cmd->argv[0], "reveal") == 0) {
        execute_reveal(cmd->argv, new_argc);
        cleanup_redirection(&redir);
        return;
    }
    
    if (strcmp(cmd->argv[0], "log") == 0) {
        // Check if redirection is needed for log command
        if (redir.input_file || redir.output_file) {
            // Fork to handle redirection for built-in command
            pid_t pid = fork();
            if (pid == 0) {
                // Child process - apply redirection
                if (redir.input_file && !apply_input_redirection(redir.input_file)) {
                    exit(1);
                }
                if (redir.output_file && !apply_output_redirection(redir.output_file, redir.append_output)) {
                    exit(1);
                }
                execute_log(cmd->argv, new_argc);
                exit(0);
            } else if (pid > 0) {
                // Parent process - wait for child
                int status;
                waitpid(pid, &status, 0);
            } else {
                perror("fork");
            }
        } else {
            // No redirection needed
            execute_log(cmd->argv, new_argc);
        }
        cleanup_redirection(&redir);
        return;
    }
    
    // Execute external command with redirection support
    execute_command_with_redirection_new(cmd->argv, new_argc, &redir);
    
    // Cleanup redirection
    cleanup_redirection(&redir);
}

// Execute all commands in the sequence
void execute_sequential_commands(cmd_sequence_t *sequence) {
    if (!sequence) return;
    
    for (int i = 0; i < sequence->count; i++) {
        sequential_cmd_t *cmd = &sequence->commands[i];
        
        // Add command to log if it's not empty
        if (cmd->raw_cmd && strlen(cmd->raw_cmd) > 0) {
            add_to_log(cmd->raw_cmd);
        }
        
        // Execute the command
        execute_single_sequential_command(cmd);
        
        // Note: We continue executing subsequent commands even if one fails
        // This is as per the requirement: "If a command fails, continue executing subsequent commands"
    }
}
