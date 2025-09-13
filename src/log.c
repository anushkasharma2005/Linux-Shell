/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"

static command_log_t log_data = {0};
static bool log_initialized = false;


// this function initializes the log system
void init_log(void) {
    if (log_initialized) return;

    memset(&log_data, 0, sizeof(log_data));  // Initialize log data, which is a circular buffer
    load_log_from_file();  // Load existing log entries from file if available
    log_initialized = true;
}


// this function returns the path to the log file
char* get_log_file_path(void) {
    if (!home) return NULL;
    
    char *log_path = malloc(PATH_MAX);
    if (!log_path) return NULL;
    
    snprintf(log_path, PATH_MAX, "%s/.shell_log", home);
    return log_path;
}

bool load_log_from_file(void) {
    char *log_path = get_log_file_path();
    if (!log_path) return false;
    
    FILE *file = fopen(log_path, "r");
    free(log_path);
    
    if (!file) {
        // File doesn't exist yet, that's okay
        return true;
    }
    
    // Read the log entries
    log_data.count = 0;
    log_data.start_index = 0;
    
    char line[MAX_COMMAND_LENGTH];
    while (fgets(line, sizeof(line), file) && log_data.count < MAX_LOG_ENTRIES) {
        // Remove trailing newline
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        
        strcpy(log_data.commands[log_data.count], line);
        log_data.count++;
    }
    
    fclose(file);
    return true;
}

bool save_log_to_file(void) {
    char *log_path = get_log_file_path();
    if (!log_path) return false;
    
    FILE *file = fopen(log_path, "w");
    free(log_path);
    
    if (!file) {
        perror("Failed to save log");
        return false;
    }
    
    // Write all commands in order (oldest to newest)
    for (int i = 0; i < log_data.count; i++) {
        int index = (log_data.start_index + i) % MAX_LOG_ENTRIES;
        fprintf(file, "%s\n", log_data.commands[index]);
    }
    
    fclose(file);
    return true;
}


void cleanup_log(void) {
    if (!log_initialized) return;
    
    save_log_to_file();
    log_initialized = false;
}

bool should_log_command(const char *command) {
    if (!command || strlen(command) == 0) {
        return false;
    }
    
    // Don't log if the command contains "log" as the first atomic command
    // Parse the command to check if any atomic command starts with "log"
    char *cmd_copy = strdup(command);
    if (!cmd_copy) return false;
    
    // Simple check: if the command starts with "log" (after skipping whitespace)
    const char *trimmed = command;
    while (*trimmed && (*trimmed == ' ' || *trimmed == '\t')) {
        trimmed++;
    }
    
    bool should_log = true;
    if (strncmp(trimmed, "log", 3) == 0) {
        // Check if it's exactly "log" or "log " (followed by space/end)
        if (trimmed[3] == '\0' || trimmed[3] == ' ' || trimmed[3] == '\t') {
            should_log = false;
        }
    }
    
    free(cmd_copy);
    
    if (!should_log) return false;
    
    // Don't log if it's identical to the last command
    if (log_data.count > 0) {
        int last_index = (log_data.start_index + log_data.count - 1) % MAX_LOG_ENTRIES;
        if (strcmp(command, log_data.commands[last_index]) == 0) {
            return false;
        }
    }
    
    return true;
}

void add_to_log(const char *command) {
    if (!log_initialized) {
        init_log();
    }
    
    if (!should_log_command(command)) {
        return;
    }
    
    if (log_data.count < MAX_LOG_ENTRIES) {
        // Log is not full yet
        strcpy(log_data.commands[log_data.count], command);
        log_data.count++;
    } else {
        // Log is full, overwrite oldest
        strcpy(log_data.commands[log_data.start_index], command);
        log_data.start_index = (log_data.start_index + 1) % MAX_LOG_ENTRIES;
    }
    
    // Save to file after each addition
    save_log_to_file();
}



// circular buffer means that when the buffer is full , we overwrite the oldest entry with the new entry
// and we are using an array to store the log entries :)  simple 

bool execute_log(char **args, int argc) {
    if (!log_initialized) {
        init_log();   // initialize the log data (which is a circular buffer) if not already done
    }
    
    if (argc == 1) {    
        // Means that there are no arguments and therefore we print all commands oldest to newest
        if (log_data.count == 0) {
            // No commands in log, print nothing
            return true;
        }
        
        for (int i = 0; i < log_data.count; i++) {
            int index = (log_data.start_index + i) % MAX_LOG_ENTRIES;
            fprintf(stdout, "%s\n", log_data.commands[index]);
        }
        return true;
    }
    
    if (argc == 2 && strcmp(args[1], "purge") == 0) {
        // Purge the log
        log_data.count = 0;
        log_data.start_index = 0;
        save_log_to_file();
        return true;
    }
    
    if (argc == 3 && strcmp(args[1], "execute") == 0) {
        // Execute command at given index  (indexed from latest to oldest)

        // fprintf(stdout, "Executing command at index %s\n", args[2]);  

        char *endptr;
        long index = strtol(args[2], &endptr, 10);
        
        if (*endptr != '\0' || index < 1 || index > log_data.count) {
            fprintf(stdout, "log: Invalid index\n");
            return false;
        }
        
        // Convert to 0-based index (newest to oldest)
        int actual_index = log_data.count - index;
        int log_index = (log_data.start_index + actual_index) % MAX_LOG_ENTRIES;
        
        // Execute the command
        char *command_to_execute = strdup(log_data.commands[log_index]);
        if (!command_to_execute) {
            return false;
        }
        
        // Parse and execute the command (don't add to log)
        if (!parse_command(command_to_execute)) {
            fprintf(stdout, "Invalid Syntax!\n");
            free(command_to_execute);
            return false;
        }
        
        // Execute the command using the same logic as main loop
        int exec_argc = 0;
        char **exec_argv = split_args(command_to_execute, &exec_argc);
        
        if (exec_argv && exec_argc > 0) {
            if (strcmp(exec_argv[0], "hop") == 0) {
                execute_hop(exec_argv, exec_argc);
            }
            else if (strcmp(exec_argv[0], "reveal") == 0) {
                execute_reveal(exec_argv, exec_argc);
            }
            else {
                execute_external_command(exec_argv, exec_argc);
            }
            
            free(exec_argv);
        }
        
        free(command_to_execute);
        return true;
    }
    
    // Invalid syntax
    fprintf(stdout, "log: Invalid syntax\n");
    return false;
}