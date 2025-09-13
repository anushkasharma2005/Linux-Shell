/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef LOG_H
#define LOG_H

#include <stdbool.h>

#define MAX_LOG_ENTRIES 15
#define MAX_COMMAND_LENGTH 4096

// Structure to store log entries
typedef struct {
    char commands[MAX_LOG_ENTRIES][MAX_COMMAND_LENGTH];
    int count;
    int start_index;  // For circular buffer
} command_log_t;

// Function to execute the log command
bool execute_log(char **args, int argc);

// Function to add a command to the log
void add_to_log(const char *command);

// Function to check if a command should be logged
bool should_log_command(const char *command);

// Function to initialize the log system
void init_log(void);

// Function to cleanup log resources
void cleanup_log(void);

// Function to load log from file
bool load_log_from_file(void);

// Function to save log to file
bool save_log_to_file(void);

// Function to get log file path
char* get_log_file_path(void);

#endif // LOG_H