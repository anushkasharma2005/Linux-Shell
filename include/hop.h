/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef HOP_H
#define HOP_H

#include <stdbool.h>

// External variables for other modules to access
extern char *previous_dir;
extern bool has_changed_dir;

// Function to execute the hop command
bool execute_hop(char **args, int argc);

// Helper function to change directory with error handling
bool change_directory(const char *path);

// Cleanup function to free allocated memory
void cleanup_hop(void);

#endif // HOP_H