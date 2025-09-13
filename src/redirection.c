/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include "redirection.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>

int parse_redirection(char **args, int argc, redirection_t *redir) {
    if (!args || !redir) return 0;
    
    // Initialize redirection structure
    redir->input_file = NULL;
    redir->output_file = NULL;
    redir->append_output = false;
    
    int new_argc = 0;
    
    for (int i = 0; i < argc; i++) {
        if (strcmp(args[i], "<") == 0) {
            // Input redirection: < filename
            if (i + 1 < argc) {
                // Free previous input file if multiple redirections (only last one takes effect)
                if (redir->input_file) {
                    free(redir->input_file);
                }
                redir->input_file = strdup(args[i + 1]);
                i++; // Skip the filename
            }
        }
        else if (strcmp(args[i], ">") == 0) {
            // Output redirection (overwrite): > filename
            if (i + 1 < argc) {
                // Free previous output file if multiple redirections
                if (redir->output_file) {
                    free(redir->output_file);
                }
                redir->output_file = strdup(args[i + 1]);
                redir->append_output = false;
                i++; // Skip the filename
            }
        }
        else if (strcmp(args[i], ">>") == 0) {
            // Output redirection (append): >> filename
            if (i + 1 < argc) {
                // Free previous output file if multiple redirections
                if (redir->output_file) {
                    free(redir->output_file);
                }
                redir->output_file = strdup(args[i + 1]);
                redir->append_output = true;
                i++; // Skip the filename
            }
        }
        else {
            // Regular argument, keep it
            args[new_argc] = args[i];
            new_argc++;
        }
    }
    
    // Null terminate the new args array
    args[new_argc] = NULL;
    
    return argc - new_argc; // Return number of arguments consumed
}

bool apply_input_redirection(const char *filename) {
    if (!filename) return false;
    
    int input_fd = open(filename, O_RDONLY);
    if (input_fd < 0) {
        fprintf(stdout, "No such file or directory\n");
        return false;
    }
    
    if (dup2(input_fd, STDIN_FILENO) < 0) {
        perror("dup2 input");
        close(input_fd);
        return false;
    }
    
    close(input_fd);
    return true;
}

bool apply_output_redirection(const char *filename, bool append) {
    if (!filename) return false;
    
    int flags = O_WRONLY | O_CREAT;
    if (append) {
        flags |= O_APPEND;
    } else {
        flags |= O_TRUNC;
    }
    
    int output_fd = open(filename, flags, 0644);
    if (output_fd < 0) {
        fprintf(stdout, "Unable to create file for writing\n");
        return false;
    }
    
    if (dup2(output_fd, STDOUT_FILENO) < 0) {
        perror("dup2 output");
        close(output_fd);
        return false;
    }
    
    close(output_fd);
    return true;
}

bool execute_command_with_redirection_new(char **args, int argc, redirection_t *redir) {
    if (!args || argc == 0 || !args[0]) {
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
        if (redir && redir->input_file) {
            if (!apply_input_redirection(redir->input_file)) {
                exit(1);
            }
        }
        
        // Handle output redirection
        if (redir && redir->output_file) {
            if (!apply_output_redirection(redir->output_file, redir->append_output)) {
                exit(1);
            }
        }
        
        // Execute the command
        if (execvp(args[0], args) == -1) {
            fprintf(stdout, "Command not found!\n");
            exit(127);
        }
    }
    else {
        // Parent process
        // Add to activities list for tracking
        add_activity_process(pid, args[0]);
        
        int status;
        waitpid(pid, &status, 0);
        
        // Remove from activities list when command completes
        remove_activity_process(pid);
        
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    
    return true;
}

bool execute_builtin_with_redirection(void (*builtin_func)(char**, int), char **args, int argc, redirection_t *redir) {
    if (!builtin_func || !args || argc == 0) {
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
        if (redir && redir->input_file) {
            if (!apply_input_redirection(redir->input_file)) {
                exit(1);
            }
        }
        
        // Handle output redirection
        if (redir && redir->output_file) {
            if (!apply_output_redirection(redir->output_file, redir->append_output)) {
                exit(1);
            }
        }
        
        // Execute the builtin function
        builtin_func(args, argc);
        exit(0);
    }
    else {
        // Parent process
        int status;
        waitpid(pid, &status, 0);
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    
    return true;
}

void cleanup_redirection(redirection_t *redir) {
    if (!redir) return;
    
    if (redir->input_file) {
        free(redir->input_file);
        redir->input_file = NULL;
    }
    
    if (redir->output_file) {
        free(redir->output_file);
        redir->output_file = NULL;
    }
    
    redir->append_output = false;
}
