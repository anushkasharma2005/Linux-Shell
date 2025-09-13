/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef ACTIVITIES_H
#define ACTIVITIES_H

#include "headers.h"

// Structure to represent a process in the activities list
typedef struct activity_process {
    pid_t pid;
    char *command_name;
    char *state;  // "Running" or "Stopped"
    struct activity_process *next;
} activity_process_t;

// Global variables for activity management
extern activity_process_t *activities_head;

// Function declarations
void init_activities_manager(void);
void cleanup_activities_manager(void);
void add_activity_process(pid_t pid, const char *command_name);
void remove_activity_process(pid_t pid);
void update_activity_status(pid_t pid, const char *state);
void execute_activities(char **argv, int argc);
void activities_wrapper(char **args, int argc);
char* get_process_state(pid_t pid);
void cleanup_terminated_processes(void);

#endif /* ACTIVITIES_H */
