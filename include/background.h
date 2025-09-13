/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef BACKGROUND_H
#define BACKGROUND_H

#include "headers.h"

// Structure to represent a background job
typedef struct background_job {
    int job_number;
    pid_t pid;
    char *command_name;
    struct background_job *next;
} background_job_t;

// Global variables for background job management
extern background_job_t *background_jobs_head;
extern int next_job_number;

// Function declarations
void init_background_manager(void);
void cleanup_background_manager(void);
int add_background_job(pid_t pid, const char *command_name);
void check_background_processes(void);
void remove_background_job(pid_t pid);
bool is_background_command(const char *input);
char* remove_background_operator(const char *input);
bool execute_background_command(char **argv, int argc, redirection_t *redir);
bool execute_builtin_background(void (*builtin_func)(char**, int), char **args, int argc, redirection_t *redir, const char *cmd_name);

// Wrapper functions for built-in commands
void hop_wrapper(char **args, int argc);
void reveal_wrapper(char **args, int argc);
void log_wrapper(char **args, int argc);

#endif /* BACKGROUND_H */
