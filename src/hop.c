/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include <sys/stat.h>

char *previous_dir = NULL;  // Store the previous directory
bool has_changed_dir = false;  // Track if we've ever changed directory (not using "-")

bool change_directory(const char *path) {
    // Check if directory exists
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stdout, "No such directory!\n");
        return false;
    }
    
    // Get current directory before changing (for previous directory tracking)
    char current_dir[PATH_MAX];
    if (getcwd(current_dir, sizeof(current_dir)) != NULL) {
        // Free previous_dir if it exists and update it
        if (previous_dir) {
            free(previous_dir);
        }
        previous_dir = strdup(current_dir);
        has_changed_dir = true;  // Mark that we've changed directory
    }
    
    // Change directory
    if (chdir(path) != 0) {
        fprintf(stdout, "No such directory!\n");
        return false;
    }
    
    return true;
}

bool execute_hop(char **args, int argc) {
    // If no arguments, change to home directory
    if (argc == 1) {
        if (home) {
            return change_directory(home);
        }
        return false;
    }
    
    // Process each argument sequentially
    for (int i = 1; i < argc; i++) {
        char *arg = args[i];
        
        if (strcmp(arg, "~") == 0) {
            // Change to home directory
            if (home) {
                if (!change_directory(home)) {
                    return false;
                }
            }
        }
        else if (strcmp(arg, ".") == 0) {
            // Do nothing (stay in current directory)
            continue;
        }
        else if (strcmp(arg, "..") == 0) {
            // Change to parent directory
            char current_dir[PATH_MAX];
            if (getcwd(current_dir, sizeof(current_dir)) != NULL) {
                // Check if we're already at root
                if (strcmp(current_dir, "/") != 0) {
                    if (!change_directory("..")) {
                        return false;
                    }
                }
                // If we're at root, do nothing
            }
        }
        else if (strcmp(arg, "-") == 0) {
            // Change to previous directory only if we've changed directory before
            // and there is a previous directory stored
            if (has_changed_dir && previous_dir) {
                char current_dir[PATH_MAX];
                if (getcwd(current_dir, sizeof(current_dir)) != NULL) {
                    char *temp_current = strdup(current_dir);
                    
                    // Change to previous directory
                    if (chdir(previous_dir) == 0) {
                        // Successfully changed, now swap current and previous
                        free(previous_dir);
                        previous_dir = temp_current;
                    } else {
                        // Failed to change directory
                        fprintf(stdout, "No such directory!\n");
                        free(temp_current);
                        return false;
                    }
                }
            }
            // If no previous directory or haven't changed directory yet, do nothing
        }
        else {
            // Change to specified path (relative or absolute)
            if (!change_directory(arg)) {
                return false;
            }
        }
    }
    
    return true;
}

// Cleanup function to free allocated memory
void cleanup_hop(void) {
    if (previous_dir) {
        free(previous_dir);
        previous_dir = NULL;
    }
    has_changed_dir = false;
}