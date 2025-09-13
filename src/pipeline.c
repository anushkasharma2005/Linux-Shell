/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include "pipeline.h"
#include "redirection.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>

// Helper function to split command line by pipes
static char** split_by_pipes(char *input, int *count) {
    if (!input || !count) return NULL;
    
    char **commands = NULL;
    int capacity = 4;
    *count = 0;
    
    commands = malloc(sizeof(char*) * capacity);
    if (!commands) return NULL;
    
    char *input_copy = strdup(input);
    char *token = strtok(input_copy, "|");
    
    while (token) {
        // Expand array if needed
        if (*count >= capacity) {
            capacity *= 2;
            char **temp = realloc(commands, sizeof(char*) * capacity);
            if (!temp) {
                free(commands);
                free(input_copy);
                return NULL;
            }
            commands = temp;
        }
        
        // Trim whitespace from token
        while (*token == ' ' || *token == '\t') token++;
        char *end = token + strlen(token) - 1;
        while (end > token && (*end == ' ' || *end == '\t')) {
            *end = '\0';
            end--;
        }
        
        commands[*count] = strdup(token);
        (*count)++;
        token = strtok(NULL, "|");
    }
    
    free(input_copy);
    return commands;
}

bool parse_cmd_pipeline(char *input, cmd_pipeline_t *pipeline) {
    if (!input || !pipeline) return false;
    
    // Initialize pipeline
    pipeline->commands = NULL;
    pipeline->count = 0;
    pipeline->background = false;
    
    // Check for background process indicator
    char *input_copy = strdup(input);
    int len = strlen(input_copy);
    if (len > 0 && input_copy[len-1] == '&') {
        pipeline->background = true;
        input_copy[len-1] = '\0';
        // Trim trailing whitespace
        len--;
        while (len > 0 && (input_copy[len-1] == ' ' || input_copy[len-1] == '\t')) {
            input_copy[len-1] = '\0';
            len--;
        }
    }
    
    // Split by pipes
    char **command_strings = split_by_pipes(input_copy, &pipeline->count);
    free(input_copy);
    
    if (!command_strings || pipeline->count == 0) {
        return false;
    }
    
    // Allocate memory for commands
    pipeline->commands = malloc(sizeof(cmd_pipeline_command_t) * pipeline->count);
    if (!pipeline->commands) {
        // Cleanup
        for (int i = 0; i < pipeline->count; i++) {
            free(command_strings[i]);
        }
        free(command_strings);
        return false;
    }
    
    // Parse each command
    for (int i = 0; i < pipeline->count; i++) {
        cmd_pipeline_command_t *cmd = &pipeline->commands[i];
        
        // Split command into arguments - need to make a copy since split_args modifies the string
        char *cmd_copy = strdup(command_strings[i]);
        int argc = 0;
        char **argv = split_args(cmd_copy, &argc);
        
        if (!argv || argc == 0) {
            // Cleanup and return error
            free(cmd_copy);
            free_cmd_pipeline(pipeline);
            for (int j = 0; j < pipeline->count; j++) {
                free(command_strings[j]);
            }
            free(command_strings);
            return false;
        }
        
        // Parse redirection for this command
        int consumed = parse_redirection(argv, argc, &cmd->redirection);
        cmd->argc = argc - consumed;
        cmd->args = argv;
        
        // We don't free cmd_copy here because split_args uses it for the tokens
        // The memory will be freed when we free the args
    }
    
    // Cleanup command strings
    for (int i = 0; i < pipeline->count; i++) {
        free(command_strings[i]);
    }
    free(command_strings);
    
    return true;
}

static bool execute_single_command(cmd_pipeline_command_t *cmd, int input_fd, int output_fd) {
    if (!cmd || !cmd->args || cmd->argc == 0) return false;
    
    // Handle input redirection
    if (cmd->redirection.input_file) {
        int file_fd = open(cmd->redirection.input_file, O_RDONLY);
        if (file_fd < 0) {
            fprintf(stdout, "No such file or directory\n");
            return false;
        }
        if (dup2(file_fd, STDIN_FILENO) < 0) {
            perror("dup2 input file");
            close(file_fd);
            return false;
        }
        close(file_fd);
    } else if (input_fd != -1) {
        // Use pipe input
        if (dup2(input_fd, STDIN_FILENO) < 0) {
            perror("dup2 pipe input");
            return false;
        }
    }
    
    // Handle output redirection
    if (cmd->redirection.output_file) {
        int flags = O_WRONLY | O_CREAT;
        if (cmd->redirection.append_output) {
            flags |= O_APPEND;
        } else {
            flags |= O_TRUNC;
        }
        
        int file_fd = open(cmd->redirection.output_file, flags, 0644);
        if (file_fd < 0) {
            fprintf(stdout, "Unable to create file for writing\n");
            return false;
        }
        if (dup2(file_fd, STDOUT_FILENO) < 0) {
            perror("dup2 output file");
            close(file_fd);
            return false;
        }
        close(file_fd);
    } else if (output_fd != -1) {
        // Use pipe output
        if (dup2(output_fd, STDOUT_FILENO) < 0) {
            perror("dup2 pipe output");
            return false;
        }
    }
    
    // Check if this is a built-in command
    if (strcmp(cmd->args[0], "hop") == 0) {
        execute_hop(cmd->args, cmd->argc);
        exit(0);
    }
    else if (strcmp(cmd->args[0], "reveal") == 0) {
        execute_reveal(cmd->args, cmd->argc);
        exit(0);
    }
    else if (strcmp(cmd->args[0], "log") == 0) {
        execute_log(cmd->args, cmd->argc);
        exit(0);
    }
    else {
        // Execute external command
        if (execvp(cmd->args[0], cmd->args) == -1) {
            fprintf(stdout, "Command not found!\n");
            exit(127);
        }
    }
    
    return true;
}

bool execute_cmd_pipeline(cmd_pipeline_t *pipeline) {
    if (!pipeline || pipeline->count == 0) return false;
    
    // Special case: single command
    if (pipeline->count == 1) {
        if (pipeline->background) {
            pid_t pid = fork();
            if (pid == 0) {
                // Child process
                execute_single_command(&pipeline->commands[0], -1, -1);
                exit(0);
            } else if (pid > 0) {
                printf("[Background process started with PID: %d]\n", pid);
                return true;
            } else {
                perror("fork");
                return false;
            }
        } else {
            pid_t pid = fork();
            if (pid == 0) {
                // Child process
                execute_single_command(&pipeline->commands[0], -1, -1);
                exit(0);
            } else if (pid > 0) {
                int status;
                waitpid(pid, &status, 0);
                return WIFEXITED(status) && WEXITSTATUS(status) == 0;
            } else {
                perror("fork");
                return false;
            }
        }
    }
    
    // Multiple commands - create pipes
    int num_pipes = pipeline->count - 1;
    int pipe_fds[num_pipes * 2];
    
    // Create all pipes
    for (int i = 0; i < num_pipes; i++) {
        if (pipe(pipe_fds + i * 2) < 0) {
            perror("pipe");
            return false;
        }
    }
    
    pid_t *pids = malloc(sizeof(pid_t) * pipeline->count);
    if (!pids) {
        perror("malloc");
        return false;
    }
    
    // Fork and execute each command
    for (int i = 0; i < pipeline->count; i++) {
        pids[i] = fork();
        
        if (pids[i] < 0) {
            perror("fork");
            free(pids);
            return false;
        }
        else if (pids[i] == 0) {
            // Child process
            
            // Determine input and output file descriptors
            int input_fd = -1;
            int output_fd = -1;
            
            // Input: from previous pipe (except for first command)
            if (i > 0) {
                input_fd = pipe_fds[(i - 1) * 2];
            }
            
            // Output: to next pipe (except for last command)
            if (i < pipeline->count - 1) {
                output_fd = pipe_fds[i * 2 + 1];
            }
            
            // Set up input redirection
            if (pipeline->commands[i].redirection.input_file) {
                int file_fd = open(pipeline->commands[i].redirection.input_file, O_RDONLY);
                if (file_fd < 0) {
                    fprintf(stdout, "No such file or directory\n");
                    exit(1);
                }
                if (dup2(file_fd, STDIN_FILENO) < 0) {
                    perror("dup2 input file");
                    exit(1);
                }
                close(file_fd);
            } else if (input_fd != -1) {
                // Use pipe input
                if (dup2(input_fd, STDIN_FILENO) < 0) {
                    perror("dup2 pipe input");
                    exit(1);
                }
            }
            
            // Set up output redirection
            if (pipeline->commands[i].redirection.output_file) {
                int flags = O_WRONLY | O_CREAT;
                if (pipeline->commands[i].redirection.append_output) {
                    flags |= O_APPEND;
                } else {
                    flags |= O_TRUNC;
                }
                
                int file_fd = open(pipeline->commands[i].redirection.output_file, flags, 0644);
                if (file_fd < 0) {
                    fprintf(stdout, "Unable to create file for writing\n");
                    exit(1);
                }
                if (dup2(file_fd, STDOUT_FILENO) < 0) {
                    perror("dup2 output file");
                    exit(1);
                }
                close(file_fd);
            } else if (output_fd != -1) {
                // Use pipe output
                if (dup2(output_fd, STDOUT_FILENO) < 0) {
                    perror("dup2 pipe output");
                    exit(1);
                }
            }
            
            // Close all pipe file descriptors in child
            for (int j = 0; j < num_pipes * 2; j++) {
                close(pipe_fds[j]);
            }
            
            // Check if this is a built-in command
            if (strcmp(pipeline->commands[i].args[0], "hop") == 0) {
                execute_hop(pipeline->commands[i].args, pipeline->commands[i].argc);
                exit(0);
            }
            else if (strcmp(pipeline->commands[i].args[0], "reveal") == 0) {
                execute_reveal(pipeline->commands[i].args, pipeline->commands[i].argc);
                exit(0);
            }
            else if (strcmp(pipeline->commands[i].args[0], "log") == 0) {
                execute_log(pipeline->commands[i].args, pipeline->commands[i].argc);
                exit(0);
            }
            else {
                // Execute external command
                if (execvp(pipeline->commands[i].args[0], pipeline->commands[i].args) == -1) {
                    fprintf(stdout, "Command not found!\n");
                    exit(127);
                }
            }
        }
    }
    
    // Parent process: close all pipe file descriptors
    for (int i = 0; i < num_pipes * 2; i++) {
        close(pipe_fds[i]);
    }
    
    // Wait for all children (unless running in background)
    bool all_success = true;
    if (!pipeline->background) {
        for (int i = 0; i < pipeline->count; i++) {
            int status;
            waitpid(pids[i], &status, 0);
            if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
                all_success = false;
            }
        }
    } else {
        printf("[Background pipeline started]\n");
    }
    
    free(pids);
    return all_success;
}

void free_cmd_pipeline(cmd_pipeline_t *pipeline) {
    if (!pipeline) return;
    
    if (pipeline->commands) {
        for (int i = 0; i < pipeline->count; i++) {
            if (pipeline->commands[i].args) {
                free(pipeline->commands[i].args);
            }
            cleanup_redirection(&pipeline->commands[i].redirection);
        }
        free(pipeline->commands);
        pipeline->commands = NULL;
    }
    
    pipeline->count = 0;
    pipeline->background = false;
}

void debug_print_cmd_pipeline(cmd_pipeline_t *pipeline) {
    if (!pipeline) {
        printf("Pipeline is NULL\n");
        return;
    }
    
    printf("Pipeline with %d commands (background: %s):\n", 
           pipeline->count, pipeline->background ? "yes" : "no");
    
    for (int i = 0; i < pipeline->count; i++) {
        printf("  Command %d: ", i);
        for (int j = 0; j < pipeline->commands[i].argc; j++) {
            printf("%s ", pipeline->commands[i].args[j]);
        }
        if (pipeline->commands[i].redirection.input_file) {
            printf("< %s ", pipeline->commands[i].redirection.input_file);
        }
        if (pipeline->commands[i].redirection.output_file) {
            printf("%s %s ", pipeline->commands[i].redirection.append_output ? ">>" : ">",
                   pipeline->commands[i].redirection.output_file);
        }
        printf("\n");
    }
}
