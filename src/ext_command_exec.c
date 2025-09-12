

// this file contains the function that are used to execute external commands that are present in the shell/bash like echo , sleep etc.



///////////////////////////////////////////////////  LLM GENERATED CODE  ////////////////////////////////////////////////////////

////////////////////////////////////////////////////////// C.1 /////////////////////////////////////////////////////////////////

#include "headers.h"
#include "ext_command_exec.h"
#include <sys/wait.h>
#include <fcntl.h>

bool execute_external_command(char **args, int argc) {
    if (!args || argc == 0 || !args[0]) {
        return false;
    }
    
    // Create a copy of args for redirection parsing
    char **args_copy = malloc(sizeof(char*) * (argc + 1));
    if (!args_copy) return false;
    
    for (int i = 0; i < argc; i++) {
        args_copy[i] = args[i];
    }
    args_copy[argc] = NULL;
    
    // Parse redirection
    redirection_t redir;
    int consumed = parse_redirection(args_copy, argc, &redir);
    
    // Adjust argc to account for consumed redirection arguments
    int new_argc = argc - consumed;
    
    // Execute command with redirection
    bool result = execute_command_with_redirection_new(args_copy, new_argc, &redir);
    
    // Cleanup
    cleanup_redirection(&redir);
    free(args_copy);
    
    return result;
}

bool execute_command_with_redirection(command_t *cmd) {
    if (!cmd || !cmd->args || cmd->argc == 0) {
        return false;
    }
    
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork");
        return false;
    }
    else if (pid == 0) {
        // Child process - handle I/O redirection
        
        // Handle input redirection
        if (cmd->input_file) {
            int input_fd = open(cmd->input_file, O_RDONLY);
            if (input_fd < 0) {
                perror("open input file");
                exit(1);
            }
            if (dup2(input_fd, STDIN_FILENO) < 0) {
                perror("dup2 input");
                exit(1);
            }
            close(input_fd);
        }
        
        // Handle output redirection
        if (cmd->output_file) {
            int flags = O_WRONLY | O_CREAT;
            if (cmd->append_output) {
                flags |= O_APPEND;
            } else {
                flags |= O_TRUNC;
            }
            
            int output_fd = open(cmd->output_file, flags, 0644);
            if (output_fd < 0) {
                perror("open output file");
                exit(1);
            }
            if (dup2(output_fd, STDOUT_FILENO) < 0) {
                perror("dup2 output");
                exit(1);
            }
            close(output_fd);
        }
        
        // Execute the command
        if (execvp(cmd->args[0], cmd->args) == -1) {
            fprintf(stdout, "Command not found!\n");
            exit(127);
        }
    }
    else {
        // Parent process
        int status;
        waitpid(pid, &status, 0);
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    
    return true;
}

bool execute_pipeline(pipeline_t *pipeline) {
    if (!pipeline || pipeline->count == 0) {
        return false;
    }
    
    // For single command, just execute with redirection
    if (pipeline->count == 1) {
        if (pipeline->background) {
            pid_t pid = fork();
            if (pid == 0) {
                // Child process - execute and exit
                execute_command_with_redirection(&pipeline->commands[0]);
                exit(0);
            } else if (pid > 0) {
                // Parent process - don't wait for background process
                printf("[Background process started with PID: %d]\n", pid);
                return true;
            } else {
                perror("fork");
                return false;
            }
        } else {
            return execute_command_with_redirection(&pipeline->commands[0]);
        }
    }
    
    // Handle pipeline with multiple commands
    int pipe_fds[2 * (pipeline->count - 1)]; // Array to store all pipe file descriptors
    
    // Create all pipes
    for (int i = 0; i < pipeline->count - 1; i++) {
        if (pipe(pipe_fds + i * 2) < 0) {
            perror("pipe");
            return false;
        }
    }
    
    pid_t *pids = malloc(sizeof(pid_t) * pipeline->count);
    
    // Create child processes for each command
    for (int i = 0; i < pipeline->count; i++) {
        pids[i] = fork();
        
        if (pids[i] < 0) {
            perror("fork");
            free(pids);
            return false;
        }
        else if (pids[i] == 0) {
            // Child process
            
            // Handle input redirection for first command
            if (i == 0 && pipeline->commands[i].input_file) {
                int input_fd = open(pipeline->commands[i].input_file, O_RDONLY);
                if (input_fd < 0) {
                    perror("open input file");
                    exit(1);
                }
                dup2(input_fd, STDIN_FILENO);
                close(input_fd);
            }
            // Connect to previous pipe for input (except first command)
            else if (i > 0) {
                dup2(pipe_fds[(i - 1) * 2], STDIN_FILENO);
            }
            
            // Handle output redirection for last command
            if (i == pipeline->count - 1 && pipeline->commands[i].output_file) {
                int flags = O_WRONLY | O_CREAT;
                if (pipeline->commands[i].append_output) {
                    flags |= O_APPEND;
                } else {
                    flags |= O_TRUNC;
                }
                
                int output_fd = open(pipeline->commands[i].output_file, flags, 0644);
                if (output_fd < 0) {
                    perror("open output file");
                    exit(1);
                }
                dup2(output_fd, STDOUT_FILENO);
                close(output_fd);
            }
            // Connect to next pipe for output (except last command)
            else if (i < pipeline->count - 1) {
                dup2(pipe_fds[i * 2 + 1], STDOUT_FILENO);
            }
            
            // Close all pipe file descriptors
            for (int j = 0; j < 2 * (pipeline->count - 1); j++) {
                close(pipe_fds[j]);
            }
            
            // Execute the command
            if (execvp(pipeline->commands[i].args[0], pipeline->commands[i].args) == -1) {
                fprintf(stdout, "Command not found!\n");
                exit(127);
            }
        }
    }
    
    // Parent process - close all pipe file descriptors
    for (int i = 0; i < 2 * (pipeline->count - 1); i++) {
        close(pipe_fds[i]);
    }
    
    // Wait for all children (unless running in background)
    if (!pipeline->background) {
        for (int i = 0; i < pipeline->count; i++) {
            int status;
            waitpid(pids[i], &status, 0);
        }
    } else {
        printf("[Background pipeline started]\n");
    }
    
    free(pids);
    return true;
}

command_t* parse_command_from_string(char *cmd_str) {
    // This is a simplified parser - you might need to integrate with your existing parser
    command_t *cmd = malloc(sizeof(command_t));
    if (!cmd) return NULL;
    
    cmd->input_file = NULL;
    cmd->output_file = NULL;
    cmd->append_output = false;
    cmd->argc = 0;
    
    // For now, use a simple split - this should be integrated with your grammar parser
    int argc = 0;
    char **argv = split_args(cmd_str, &argc);
    
    cmd->args = argv;
    cmd->argc = argc;
    
    return cmd;
}

void free_command(command_t *cmd) {
    if (!cmd) return;
    
    if (cmd->args) {
        for (int i = 0; i < cmd->argc; i++) {
            free(cmd->args[i]);
        }
        free(cmd->args);
    }
    
    free(cmd->input_file);
    free(cmd->output_file);
    free(cmd);
}

void free_pipeline(pipeline_t *pipeline) {
    if (!pipeline) return;
    
    for (int i = 0; i < pipeline->count; i++) {
        free_command(&pipeline->commands[i]);
    }
    
    free(pipeline->commands);
    free(pipeline);
}

bool execute_command_group(char *cmd_group_str, bool background) {
    // For now, treat the entire command group as a single command
    // This should be enhanced to properly parse pipes and redirections
    
    int argc = 0;
    char **argv = split_args(cmd_group_str, &argc);
    
    if (!argv || argc == 0) {
        free(argv);
        return false;
    }
    
    // Create a simple command structure
    command_t cmd;
    cmd.args = argv;
    cmd.argc = argc;
    cmd.input_file = NULL;
    cmd.output_file = NULL;
    cmd.append_output = false;
    
    // Create a simple pipeline
    pipeline_t pipeline;
    pipeline.commands = &cmd;
    pipeline.count = 1;
    pipeline.background = background;
    
    bool result = execute_pipeline(&pipeline);
    
    // Don't free cmd since it's on stack and argv will be freed by caller
    return result;
}   

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////