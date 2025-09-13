/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"
#include "ping.h"
#include <signal.h>
#include <errno.h>
#include <ctype.h>

// Check if a string represents a valid number
bool is_valid_number(const char *str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    // Handle negative numbers
    if (*str == '-') {
        str++;
        if (*str == '\0') {
            return false;
        }
    }
    
    // Check if all remaining characters are digits
    while (*str) {
        if (!isdigit(*str)) {
            return false;
        }
        str++;
    }
    
    return true;
}

// Check if a PID exists by trying to send signal 0 (which doesn't actually send a signal)
bool is_valid_pid(pid_t pid) {
    if (pid <= 0) {
        return false;
    }
    
    // Signal 0 is a special case - it checks if the process exists without sending a signal
    if (kill(pid, 0) == 0) {
        return true;
    }
    
    // If kill() failed, check errno to determine the reason
    if (errno == ESRCH) {
        return false; // Process doesn't exist
    }
    
    // Other errors (like EPERM) mean the process exists but we don't have permission
    return true;
}

// Execute the ping command
void execute_ping(char **argv, int argc) {
    // Check if we have the correct number of arguments
    if (argc != 3) {
        fprintf(stdout, "Usage: ping <pid> <signal_number>\n");
        return;
    }
    
    // Validate PID argument
    if (!is_valid_number(argv[1])) {
        fprintf(stdout, "Invalid syntax!\n");
        return;
    }
    
    // Validate signal number argument
    if (!is_valid_number(argv[2])) {
        fprintf(stdout, "Invalid syntax!\n");
        return;
    }
    
    // Convert arguments to integers
    pid_t pid = (pid_t)atoi(argv[1]);
    int signal_number = atoi(argv[2]);
    
    // Check if PID is valid (positive)
    if (pid <= 0) {
        fprintf(stdout, "Invalid syntax!\n");
        return;
    }
    
    // Apply modulo 32 to the signal number
    int actual_signal = signal_number % 32;
    
    // Check if the process exists
    if (!is_valid_pid(pid)) {
        fprintf(stdout, "No such process found\n");
        return;
    }
    
    // Send the signal
    if (kill(pid, actual_signal) == 0) {
        fprintf(stdout, "Sent signal %d to process with pid %d\n", signal_number, pid);
    } else {
        // Handle different error cases
        switch (errno) {
            case ESRCH:
                fprintf(stdout, "No such process found\n");
                break;
            case EPERM:
                fprintf(stdout, "Permission denied\n");
                break;
            case EINVAL:
                fprintf(stdout, "Invalid signal\n");
                break;
            default:
                perror("ping");
                break;
        }
    }
}

// Wrapper function for background execution
void ping_wrapper(char **args, int argc) {
    execute_ping(args, argc);
}
