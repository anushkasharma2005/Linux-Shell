/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"

// External variables from hop.c that we need to access
extern char *previous_dir;
extern bool has_changed_dir;

// Comparison function for sorting directory entries lexicographically
int compare_entries(const void *a, const void *b) {
    const char *name_a = *(const char **)a;
    const char *name_b = *(const char **)b;
    return strcmp(name_a, name_b);
}

char* resolve_reveal_path(const char *arg) {
    if (!arg) {
        // No argument, use current directory
        char *cwd = malloc(PATH_MAX);
        if (getcwd(cwd, PATH_MAX) != NULL) {
            return cwd;
        }
        free(cwd);
        return NULL;
    }
    
    if (strcmp(arg, "~") == 0) {
        // Home directory
        return home ? strdup(home) : NULL;
    }
    else if (strcmp(arg, ".") == 0) {
        // Current directory
        char *cwd = malloc(PATH_MAX);
        if (getcwd(cwd, PATH_MAX) != NULL) {
            return cwd;
        }
        free(cwd);
        return NULL;
    }
    else if (strcmp(arg, "..") == 0) {
        // Parent directory
        char *cwd = malloc(PATH_MAX);
        if (getcwd(cwd, PATH_MAX) != NULL) {
            char *parent = strdup(cwd);
            // Find last '/' and truncate there
            char *last_slash = strrchr(parent, '/');
            if (last_slash && last_slash != parent) {
                *last_slash = '\0';
            } else if (last_slash == parent) {
                // We're at root level
                strcpy(parent, "/");
            }
            free(cwd);
            return parent;
        }
        free(cwd);
        return NULL;
    }
    else if (strcmp(arg, "-") == 0) {
        // Previous directory
        if (has_changed_dir && previous_dir) {
            return strdup(previous_dir);
        }
        return NULL;  // Will cause "No such directory!" to be printed
    }
    else {
        // Regular path (relative or absolute)
        return strdup(arg);
    }
}

bool list_directory(const char *path, bool show_hidden, bool line_format) {
    DIR *dir = opendir(path);
    if (!dir) {
        fprintf(stdout, "No such directory!\n");
        return false;
    }
    
    // Collect all directory entries
    char **entries = NULL;
    int count = 0;
    int capacity = 16;
    
    entries = malloc(sizeof(char*) * capacity);
    if (!entries) {
        closedir(dir);
        return false;
    }
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and .. entries unless show_hidden is true
        if (!show_hidden && (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)) {
            continue;
        }
        
        // Skip hidden files if show_hidden is false
        if (!show_hidden && entry->d_name[0] == '.') {
            continue;
        }
        
        // Expand array if needed
        if (count >= capacity) {
            capacity *= 2;
            char **temp = realloc(entries, sizeof(char*) * capacity);
            if (!temp) {
                // Cleanup and return error
                for (int i = 0; i < count; i++) {
                    free(entries[i]);
                }
                free(entries);
                closedir(dir);
                return false;
            }
            entries = temp;
        }
        
        entries[count] = strdup(entry->d_name);
        count++;
    }
    
    closedir(dir);
    
    // Sort entries lexicographically
    qsort(entries, count, sizeof(char*), compare_entries);
    
    // Print entries
    if (line_format) {
        // One entry per line
        for (int i = 0; i < count; i++) {
            fprintf(stdout, "%s\n", entries[i]);
        }
    } else {
        // Space-separated format like ls
        for (int i = 0; i < count; i++) {
            fprintf(stdout, "%s", entries[i]);
            if (i < count - 1) {
                fprintf(stdout, " ");
            }
        }
        if (count > 0) {
            fprintf(stdout, "\n");
        }
    }
    
    // Cleanup
    for (int i = 0; i < count; i++) {
        free(entries[i]);
    }
    free(entries);
    
    return true;
}

bool execute_reveal(char **args, int argc) {
    bool show_hidden = false;
    bool line_format = false;
    char *target_path = NULL;
    int path_args = 0;
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        if (args[i][0] == '-' && strcmp(args[i], "-") != 0) {
            // Parse flags (but not the "-" path argument)
            for (int j = 1; args[i][j] != '\0'; j++) {
                if (args[i][j] == 'a') {
                    show_hidden = true;
                } else if (args[i][j] == 'l') {
                    line_format = true;
                } else {
                    // Invalid flag - but according to examples, we should ignore invalid flags
                    // and just continue parsing
                    continue;
                }
            }
        } else {
            // This is a path argument (including "-")
            path_args++;
            if (path_args > 1) {
                fprintf(stdout, "reveal: Invalid Syntax!\n");
                return false;
            }
            target_path = args[i];
        }
    }
    
    // Resolve the target path
    char *resolved_path = resolve_reveal_path(target_path);
    
    if (!resolved_path) {
        fprintf(stdout, "No such directory!\n");
        return false;
    }
    
    // Check if the resolved path exists and is a directory
    struct stat st;
    if (stat(resolved_path, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stdout, "No such directory!\n");
        free(resolved_path);
        return false;
    }
    
    // List the directory
    bool result = list_directory(resolved_path, show_hidden, line_format);
    
    free(resolved_path);
    return result;
}