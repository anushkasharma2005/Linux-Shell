/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include "activities.h"
#include <sys/wait.h>
#include <signal.h>

// Global variables for activity management
activity_process_t *activities_head = NULL;

// Initialize activities manager
void init_activities_manager(void) {
    activities_head = NULL;
}

// Cleanup activities manager
void cleanup_activities_manager(void) {
    activity_process_t *current = activities_head;
    while (current) {
        activity_process_t *next = current->next;
        if (current->command_name) {
            free(current->command_name);
        }
        if (current->state) {
            free(current->state);
        }
        free(current);
        current = next;
    }
    activities_head = NULL;
}

// Get the current state of a process by checking /proc/[pid]/stat
char* get_process_state(pid_t pid) {
    char proc_path[256];
    snprintf(proc_path, sizeof(proc_path), "/proc/%d/stat", pid);
    
    FILE *stat_file = fopen(proc_path, "r");
    if (!stat_file) {
        return NULL; // Process doesn't exist anymore
    }
    
    char line[1024];
    if (fgets(line, sizeof(line), stat_file) == NULL) {
        fclose(stat_file);
        return NULL;
    }
    fclose(stat_file);
    
    // Parse the stat file to get the state
    // Format: pid (comm) state ...
    // We need to find the state character after the command name in parentheses
    char *state_start = NULL;
    int paren_count = 0;
    
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '(') {
            paren_count++;
        } else if (line[i] == ')') {
            paren_count--;
            if (paren_count == 0) {
                // Found the end of command name, state is next non-space character
                i++; // Skip the ')'
                while (line[i] == ' ') i++; // Skip spaces
                state_start = &line[i];
                break;
            }
        }
    }
    
    if (!state_start) {
        return NULL;
    }
    
    char state_char = *state_start;
    switch (state_char) {
        case 'R': // Running
        case 'S': // Sleeping (interruptible)
        case 'D': // Waiting (uninterruptible)
            return strdup("Running");
        case 'T': // Stopped (on a signal)
        case 't': // Tracing stop
            return strdup("Stopped");
        case 'Z': // Zombie
        case 'X': // Dead
        default:
            return NULL; // Process is dead/zombie, should be removed
    }
}

// Add a new process to the activities list
void add_activity_process(pid_t pid, const char *command_name) {
    activity_process_t *new_activity = malloc(sizeof(activity_process_t));
    if (!new_activity) {
        perror("malloc");
        return;
    }
    
    new_activity->pid = pid;
    new_activity->command_name = strdup(command_name ? command_name : "unknown");
    new_activity->state = strdup("Running"); // Initially running
    new_activity->next = activities_head;
    activities_head = new_activity;
}

// Remove a process from the activities list
void remove_activity_process(pid_t pid) {
    activity_process_t **current = &activities_head;
    
    while (*current) {
        if ((*current)->pid == pid) {
            activity_process_t *to_remove = *current;
            *current = (*current)->next;
            
            if (to_remove->command_name) {
                free(to_remove->command_name);
            }
            if (to_remove->state) {
                free(to_remove->state);
            }
            free(to_remove);
            return;
        }
        current = &((*current)->next);
    }
}

// Update the status of a process
void update_activity_status(pid_t pid, const char *state) {
    activity_process_t *current = activities_head;
    
    while (current) {
        if (current->pid == pid) {
            if (current->state) {
                free(current->state);
            }
            current->state = strdup(state);
            return;
        }
        current = current->next;
    }
}

// Clean up terminated processes from the activities list
void cleanup_terminated_processes(void) {
    activity_process_t **current = &activities_head;
    
    while (*current) {
        char *current_state = get_process_state((*current)->pid);
        
        if (!current_state) {
            // Process doesn't exist anymore, remove it
            activity_process_t *to_remove = *current;
            *current = (*current)->next;
            
            if (to_remove->command_name) {
                free(to_remove->command_name);
            }
            if (to_remove->state) {
                free(to_remove->state);
            }
            free(to_remove);
        } else {
            // Update the state and move to next
            if ((*current)->state) {
                free((*current)->state);
            }
            (*current)->state = current_state;
            current = &((*current)->next);
        }
    }
}

// Comparison function for sorting activities by command name
int compare_activities(const void *a, const void *b) {
    activity_process_t *activity_a = *(activity_process_t **)a;
    activity_process_t *activity_b = *(activity_process_t **)b;
    
    return strcmp(activity_a->command_name, activity_b->command_name);
}

// Execute the activities command
void execute_activities(char **argv, int argc) {
    // First, clean up any terminated processes
    cleanup_terminated_processes();
    
    // Count the number of activities
    int count = 0;
    activity_process_t *current = activities_head;
    while (current) {
        count++;
        current = current->next;
    }
    
    if (count == 0) {
        return; // No activities to display
    }
    
    // Create an array of pointers for sorting
    activity_process_t **activities_array = malloc(count * sizeof(activity_process_t *));
    if (!activities_array) {
        perror("malloc");
        return;
    }
    
    // Fill the array
    current = activities_head;
    for (int i = 0; i < count; i++) {
        activities_array[i] = current;
        current = current->next;
    }
    
    // Sort the array lexicographically by command name
    qsort(activities_array, count, sizeof(activity_process_t *), compare_activities);
    
    // Print the sorted activities
    for (int i = 0; i < count; i++) {
        printf("[%d] : %s - %s\n", 
               activities_array[i]->pid, 
               activities_array[i]->command_name, 
               activities_array[i]->state);
    }
    
    free(activities_array);
}

// Wrapper function for background execution
void activities_wrapper(char **args, int argc) {
    execute_activities(args, argc);
}
