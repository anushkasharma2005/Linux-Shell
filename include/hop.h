#ifndef HOP_H
#define HOP_H

#include <stdbool.h>

// Function to execute the hop command
bool execute_hop(char **args, int argc);

// Helper function to change directory with error handling
bool change_directory(const char *path);
void cleanup_hop(void);

#endif // HOP_H