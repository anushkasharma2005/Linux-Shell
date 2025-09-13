/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <sys/wait.h>

#include "headers.h"
#include "redirection.h"
#include "pipeline.h"

char *home = NULL;   // this will contain the home directory path
char *username = NULL; // Define the username variable
char *system_name = NULL; // Define the system_name variable

void set_home_directory() {
    // home dir is the dir where this code is running

	char cwd_name[PATH_MAX];

	if (getcwd(cwd_name, sizeof(cwd_name)) != NULL) {
		home = strdup(cwd_name);  // setting home to current working directory
	} else {
		const char *pwd = "~/";
		home = strdup(pwd);
	}
}

void set_username() {
    // Get the username of the current user
    username = getenv("USER");
    if (!username) {
        username = "Username";
    }
}

void set_system_name() {
    char hostname[HOST_NAME_MAX];
    if (gethostname(hostname, sizeof(hostname)) == 0) {   // it it is not set 
        system_name = strdup(hostname);
    } else {
        system_name = strdup("SystemName");
    }
}


int main(void) {

	set_home_directory();
	set_username(); // Initialize the username
	set_system_name(); // Initialize the system name
	
    init_log(); 
    init_background_manager(); // Initialize background job manager
    init_activities_manager(); // Initialize activities manager

	fprintf(stdout, "%s", ANSI_CLEAR_SCREEN);  // this will clear the screen on startup

	while (1) {

        // Check for completed background processes before showing prompt
        check_background_processes();

		print_prompt();  // this is in io_handle.c

		char *input_line = read_input_line();  

        char *input_cpy = strdup(input_line);

		if (!input_line){ 
			break; 
		}

		if (input_line[0] == '\0'){ 
			free(input_line); continue; 
		}

        // Parse the command based on the grammar
        if (!parse_command(input_line)) {
            fprintf(stdout, "%sInvalid Syntax!%s\n", ANSI_COLOR_RED, ANSI_COLOR_RESET);
            free(input_line);
            free(input_cpy);
            continue;
        }

        // Check if this is a background command (ends with &)
        bool is_background = is_background_command(input_line);
        char *clean_input = NULL;
        
        if (is_background) {
            clean_input = remove_background_operator(input_line);
            if (!clean_input) {
                free(input_line);
                free(input_cpy);
                continue;
            }
        } else {
            clean_input = strdup(input_line);
        }

        // Check if this is a sequential command (contains ';')
        if (has_sequential_commands(clean_input)) {
            // Handle as sequential execution
            cmd_sequence_t sequence;
            if (parse_sequential_commands(clean_input, &sequence)) {
                execute_sequential_commands(&sequence);
                free_cmd_sequence(&sequence);
            } else {
                fprintf(stdout, "%sInvalid Syntax!%s\n", ANSI_COLOR_RED, ANSI_COLOR_RESET);
            }
            
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }

        // Check if this is a pipeline (contains '|')
        if (strchr(clean_input, '|') != NULL) {
            // Handle as pipeline
            add_to_log(input_cpy);
            
            cmd_pipeline_t pipeline;
            if (parse_cmd_pipeline(clean_input, &pipeline)) {
                execute_cmd_pipeline(&pipeline);
                free_cmd_pipeline(&pipeline);
            } else {
                fprintf(stdout, "%sInvalid Syntax!%s\n", ANSI_COLOR_RED, ANSI_COLOR_RESET);
            }
            
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }

		int argc = 0;  // this will store the arg count 
		char **argv = split_args(clean_input, &argc); // this will contain alll the arguements . argv == arguement vector :)

		if (!argv || argc == 0) {  // if there are no arguments
			free(argv); 
            free(input_line);
            free(input_cpy);
            free(clean_input);
			continue;
		}

		// Parse redirection first
		redirection_t redir;
		int consumed = parse_redirection(argv, argc, &redir);
		int new_argc = argc - consumed;

		// now argv[0] contains the command to run and argv[1] contains the first argument & so on...

		if (strcmp(argv[0], "exit") == 0) {
            cleanup_hop(); // Clean up hop resources
            cleanup_redirection(&redir);
            cleanup_background_manager(); // Clean up background jobs
            cleanup_activities_manager(); // Clean up activities
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            break;
        } 
        else if (strcmp(argv[0], "hop") == 0) {
            add_to_log(input_cpy); 
            
            if (is_background) {
                execute_builtin_background(hop_wrapper, argv, new_argc, &redir, "hop");
            } else {
                execute_hop(argv, new_argc);
            }
            
            cleanup_redirection(&redir);
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }
        else if (strcmp(argv[0], "reveal") == 0) {
            add_to_log(input_cpy); 
            
            if (is_background) {
                execute_builtin_background(reveal_wrapper, argv, new_argc, &redir, "reveal");
            } else {
                execute_reveal(argv, new_argc);
            }
            
            cleanup_redirection(&redir);
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }
        else if (strcmp(argv[0], "log") == 0) {
            if (is_background) {
                execute_builtin_background(log_wrapper, argv, new_argc, &redir, "log");
            } else {
                // Check if redirection is needed
                if (redir.input_file || redir.output_file) {
                    // Fork to handle redirection for built-in command
                    pid_t pid = fork();
                    if (pid == 0) {
                        // Child process - apply redirection
                        if (redir.input_file && !apply_input_redirection(redir.input_file)) {
                            exit(1);
                        }
                        if (redir.output_file && !apply_output_redirection(redir.output_file, redir.append_output)) {
                            exit(1);
                        }
                        execute_log(argv, new_argc);
                        exit(0);
                    } else if (pid > 0) {
                        // Parent process - wait for child
                        int status;
                        waitpid(pid, &status, 0);
                    } else {
                        perror("fork");
                    }
                } else {
                    // No redirection needed
                    execute_log(argv, new_argc);
                }
            }
            
            cleanup_redirection(&redir);
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }
        else if (strcmp(argv[0], "activities") == 0) {
            if (is_background) {
                execute_builtin_background(activities_wrapper, argv, new_argc, &redir, "activities");
            } else {
                // Check if redirection is needed
                if (redir.input_file || redir.output_file) {
                    // Fork to handle redirection for built-in command
                    pid_t pid = fork();
                    if (pid == 0) {
                        // Child process - apply redirection
                        if (redir.input_file && !apply_input_redirection(redir.input_file)) {
                            exit(1);
                        }
                        if (redir.output_file && !apply_output_redirection(redir.output_file, redir.append_output)) {
                            exit(1);
                        }
                        execute_activities(argv, new_argc);
                        exit(0);
                    } else if (pid > 0) {
                        // Parent process - wait for child
                        int status;
                        waitpid(pid, &status, 0);
                    } else {
                        perror("fork");
                    }
                } else {
                    // No redirection needed
                    execute_activities(argv, new_argc);
                }
            }
            
            cleanup_redirection(&redir);
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }
        else if (strcmp(argv[0], "ping") == 0) {
            if (is_background) {
                execute_builtin_background(ping_wrapper, argv, new_argc, &redir, "ping");
            } else {
                // Check if redirection is needed
                if (redir.input_file || redir.output_file) {
                    // Fork to handle redirection for built-in command
                    pid_t pid = fork();
                    if (pid == 0) {
                        // Child process - apply redirection
                        if (redir.input_file && !apply_input_redirection(redir.input_file)) {
                            exit(1);
                        }
                        if (redir.output_file && !apply_output_redirection(redir.output_file, redir.append_output)) {
                            exit(1);
                        }
                        execute_ping(argv, new_argc);
                        exit(0);
                    } else if (pid > 0) {
                        // Parent process - wait for child
                        int status;
                        waitpid(pid, &status, 0);
                    } else {
                        perror("fork");
                    }
                } else {
                    // No redirection needed
                    execute_ping(argv, new_argc);
                }
            }
            
            cleanup_redirection(&redir);
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }
        else {
			// Execute external command
            add_to_log(input_cpy); 
            
            if (is_background) {
                execute_background_command(argv, new_argc, &redir);
            } else {
                execute_command_with_redirection_new(argv, new_argc, &redir);
            }
            
            // Cleanup
            cleanup_redirection(&redir);
            free(argv);
            free(input_line);
            free(input_cpy);
            free(clean_input);
            continue;
        }
    }
    
    cleanup_hop(); // Clean up hop resources before exit
    cleanup_log(); // Clean up log resources before exit
    cleanup_background_manager(); // Clean up background jobs before exit
    cleanup_activities_manager(); // Clean up activities before exit

    return 0;
}
