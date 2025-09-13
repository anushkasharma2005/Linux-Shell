/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include "background.h"
#include "activities.h"
#include <fcntl.h>
#include <sys/wait.h>

// Global variables for background job management
background_job_t *background_jobs_head = NULL;
int next_job_number = 1;

// Initialize background job manager
void init_background_manager(void) {
    background_jobs_head = NULL;
    next_job_number = 1;
}

// Cleanup background job manager
void cleanup_background_manager(void) {
    background_job_t *current = background_jobs_head;
    while (current) {
        background_job_t *next = current->next;
        if (current->command_name) {
            free(current->command_name);
        }
        free(current);
        current = next;
    }
    background_jobs_head = NULL;
}

// Add a new background job to the list
int add_background_job(pid_t pid, const char *command_name) {
    background_job_t *new_job = malloc(sizeof(background_job_t));
    if (!new_job) {
        perror("malloc");
        return -1;
    }
    
    new_job->job_number = next_job_number++;
    new_job->pid = pid;
    new_job->command_name = strdup(command_name ? command_name : "unknown");
    new_job->next = background_jobs_head;
    background_jobs_head = new_job;
    
    return new_job->job_number;
}

// Remove a background job from the list
void remove_background_job(pid_t pid) {
    background_job_t **current = &background_jobs_head;
    
    while (*current) {
        if ((*current)->pid == pid) {
            background_job_t *to_remove = *current;
            *current = (*current)->next;
            
            if (to_remove->command_name) {
                free(to_remove->command_name);
            }
            free(to_remove);
            return;
        }
        current = &((*current)->next);
    }
}

// Check for completed background processes
void check_background_processes(void) {
    int status;
    pid_t pid;
    
    // Check for any completed child processes without blocking
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Find the job in our list
        background_job_t *current = background_jobs_head;
        while (current) {
            if (current->pid == pid) {
                // Print completion message
                if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                    printf("%s with pid %d exited normally\n", 
                           current->command_name, pid);
                } else {
                    printf("%s with pid %d exited abnormally\n", 
                           current->command_name, pid);
                }
                
                // Remove the job from our list
                remove_background_job(pid);
                
                // Also remove from activities list
                remove_activity_process(pid);
                break;
            }
            current = current->next;
        }
    }
}

// Check if a command should run in background (ends with &)
bool is_background_command(const char *input) {
    if (!input) return false;
    
    // Find the last non-whitespace character
    int len = strlen(input);
    int i = len - 1;
    
    // Skip trailing whitespace
    while (i >= 0 && (input[i] == ' ' || input[i] == '\t' || input[i] == '\n')) {
        i--;
    }
    
    // Check if the last non-whitespace character is &
    return (i >= 0 && input[i] == '&');
}

// Remove the background operator (&) from the command
char* remove_background_operator(const char *input) {
    if (!input) return NULL;
    
    char *result = strdup(input);
    if (!result) return NULL;
    
    int len = strlen(result);
    int i = len - 1;
    
    // Find and remove the last &
    while (i >= 0) {
        if (result[i] == '&') {
            result[i] = '\0';
            break;
        } else if (result[i] != ' ' && result[i] != '\t' && result[i] != '\n') {
            // Found non-whitespace that's not &, so no & at end
            break;
        }
        i--;
    }
    
    // Remove trailing whitespace after removing &
    len = strlen(result);
    i = len - 1;
    while (i >= 0 && (result[i] == ' ' || result[i] == '\t' || result[i] == '\n')) {
        result[i] = '\0';
        i--;
    }
    
    return result;
}

// Execute a command in the background
bool execute_background_command(char **argv, int argc, redirection_t *redir) {
    if (!argv || argc == 0 || !argv[0]) {
        return false;
    }
    
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork");
        return false;
    }
    else if (pid == 0) {
        // Child process
        
        // Background processes should not have access to terminal input
        // Redirect stdin to /dev/null
        int dev_null = open("/dev/null", O_RDONLY);
        if (dev_null >= 0) {
            dup2(dev_null, STDIN_FILENO);
            close(dev_null);
        }
        
        // Handle output redirection if specified
        if (redir && redir->input_file) {
            if (!apply_input_redirection(redir->input_file)) {
                exit(1);
            }
        }
        
        if (redir && redir->output_file) {
            if (!apply_output_redirection(redir->output_file, redir->append_output)) {
                exit(1);
            }
        }
        
        // Execute the command
        if (execvp(argv[0], argv) == -1) {
            fprintf(stderr, "Command not found!\n");
            exit(127);
        }
    }
    else {
        // Parent process
        // Add job to background job list
        int job_number = add_background_job(pid, argv[0]);
        
        // Add to activities list
        add_activity_process(pid, argv[0]);
        
        // Print job information
        printf("[%d] %d\n", job_number, pid);
        
        return true;
    }
    
    return false;
}

// Execute built-in command in background
bool execute_builtin_background(void (*builtin_func)(char**, int), char **args, int argc, redirection_t *redir, const char *cmd_name) {
    if (!builtin_func || !args || argc == 0) {
        return false;
    }
    
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork");
        return false;
    }
    else if (pid == 0) {
        // Child process
        
        // Background processes should not have access to terminal input
        int dev_null = open("/dev/null", O_RDONLY);
        if (dev_null >= 0) {
            dup2(dev_null, STDIN_FILENO);
            close(dev_null);
        }
        
        // Handle redirection
        if (redir && redir->input_file) {
            if (!apply_input_redirection(redir->input_file)) {
                exit(1);
            }
        }
        
        if (redir && redir->output_file) {
            if (!apply_output_redirection(redir->output_file, redir->append_output)) {
                exit(1);
            }
        }
        
        // Execute built-in command
        builtin_func(args, argc);
        exit(0);
    }
    else {
        // Parent process
        int job_number = add_background_job(pid, cmd_name);
        
        // Add to activities list
        add_activity_process(pid, cmd_name);
        
        printf("[%d] %d\n", job_number, pid);
        return true;
    }
    
    return false;
}

// Wrapper functions for built-in commands to match void signature
void hop_wrapper(char **args, int argc) {
    execute_hop(args, argc);
}

void reveal_wrapper(char **args, int argc) {
    execute_reveal(args, argc);
}

void log_wrapper(char **args, int argc) {
    execute_log(args, argc);
}
