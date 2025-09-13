/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#include "headers.h"

//////////////////////////////////////////////////////////// part A.1 and A.2//////////////////////////////////////////////////////////

void print_prompt() {
    // this function will print the shell prompt <username@hostname:path>. 

	char cwd[PATH_MAX];                  
	const char *display_path = NULL;                // This will hold the path to be displayed in the prompt


	if (get_pwd(cwd, sizeof(cwd))) {
		size_t home_length = 0; 
		
		if(home){ 
			home_length = strlen(home);  // home_length stores the length of the home directory it is needed because cwd may be subdirectory of home
		}

		if (home && strncmp(cwd, home, home_length) == 0) { // if it a sub dir of home

			if(cwd[home_length] == '\0') {
				display_path = "~";
			} else if (cwd[home_length] == '/') {
				// show ~/rest
				static char tmp[PATH_MAX + 2];
				tmp[0] = '~';
				tmp[1] = '\0';
				strncat(tmp, cwd + home_length, sizeof(tmp) - 2);
				display_path = tmp;
			}
		} 
	}

	if (!display_path) display_path = cwd[0] ? cwd : (home ? home : "");


	fprintf(stdout, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", 
		ANSI_COLOR_BOLD, ANSI_COLOR_CYAN, "<", username,"@" , system_name, ":",
		ANSI_COLOR_RESET,ANSI_COLOR_BOLD, ANSI_COLOR_GREEN, display_path, 
		ANSI_COLOR_BOLD, ANSI_COLOR_CYAN, ">") ;
	fprintf(stdout, ANSI_COLOR_RESET " ");
	fflush(stdout);
}



char *read_input_line(void) {
	char *line = NULL;
	size_t cap = 0;
	ssize_t n = getline(&line, &cap, stdin); // read the complete input line from stdin file 

	if (n < 0) { // if no input is received return NULL
		free(line);
		return NULL;
	}

	if (n > 0 && line[n-1] == '\n')   // remove the trailing newline char if it is there in the input. 
	{ 
		line[n-1] = '\0';
	}

	return line;
}



char **split_args(char *input_line, int *argc_out) {

	// assuming that the the atguements are seperated by whitespace
	int capacity = 8, argc = 0;  // capacity is the current capacity of the argument vector

	char **argv = malloc(sizeof(char*) * capacity);
	if (!argv){
		return NULL;    
	}

	char *saveptr = NULL;   // this pointer will be used to save the context between successive calls to strtok_r. strtok_r function basically tokenizes the input string.

	for (char *token = strtok_r(input_line, " \t", &saveptr); token; token = strtok_r(NULL, " \t", &saveptr)) { // this loop will iterate over each token in the input line. Also here \t is used because it is a whitespace character.
		if (argc == capacity) {   // if the number of args are more than the capacity we double the capacity
			capacity *= 2;
			char **n = realloc(argv, sizeof(char*) * capacity);

			if(!n){ 
				free(argv); 
				return NULL; 
			}
			argv = n;
		}

		argv[argc++] = token;  // add the token to the argument vector
	}


	if (argc == capacity) {  // if the number of args is same as the capacity we increase the capacity by one because we nave to add null terminator
		char **n = realloc(argv, sizeof(char*) * (capacity + 1));
		if(!n){ 
			free(argv); 
			return NULL; 
		}
		argv = n;
	}

	argv[argc] = NULL;  // setting the null terminator. It is important because it allows us to know where the argument list ends.

	if(argc_out){
		*argc_out = argc;
	}

	return argv; // return the argument vector
}


bool get_pwd(char *pwd_str, size_t pwd_strlen) {
	if (!pwd_str || pwd_strlen == 0) return false;
	char *res = getcwd(pwd_str, pwd_strlen);
	return res != NULL;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


bool is_whitespace(char input) {
    return input == ' ' || input == '\t' || input == '\n' || input == '\r';
}


// this function will skip all whitespace at current position
const char* skip_whitespace(const char* input) {
    while (*input && is_whitespace(*input)) {
        input++;
    }
    return input;
}


// This function will parse a name token (any character except |&><;)
const char* parse_name(const char* input, bool* success) {
    if (!*input || *input == '|' || *input == '&' || *input == '>' || *input == '<' || *input == ';') {
        *success = false;
        return input;
    }
    
    // here we are trying to skip past all valid name characters
    while (*input && *input != '|' && *input != '&' && *input != '>' && *input != '<' && *input != ';') {
        input++;
    }
    
    *success = true;
    return input;
}

// here we are parsing input redirection (< name)
const char* parse_input(const char* input, bool* success) {
    if (*input != '<') {
        *success = false;
        return input;
    }
    
    input++; // Skip '<'
    input = skip_whitespace(input);
    
    bool name_success = false;
    const char* next = parse_name(input, &name_success);
    
    *success = name_success;
    return next;
}

// Parse output redirection (> name or >> name)
const char* parse_output(const char* input, bool* success) {
    if (*input != '>') {
        *success = false;
        return input;
    }
    
    input++; // Skip '>'
    
    // Check for >> case
    if (*input == '>') {
        input++; // Skip second '>'
    }
    
    input = skip_whitespace(input);
    
    bool name_success = false;
    const char* next = parse_name(input, &name_success);
    
    *success = name_success;
    return next;
}

// Parse atomic command (name (name | input | output)*)
const char* parse_atomic(const char* input, bool* success) {
    input = skip_whitespace(input);
    
    // Parse first name
    bool name_success = false;
    input = parse_name(input, &name_success);
    
    if (!name_success) {
        *success = false;
        return input;
    }
    
    // Parse any number of arguments (name | input | output)
    while (true) {
        const char* prev = input;
        input = skip_whitespace(input);
        
        // If end of input or special character, stop parsing arguments
        if (!*input || *input == '|' || *input == '&' || *input == ';') {
            break;
        }
        
        // Try to parse input redirection
        bool input_success = false;
        const char* after_input = parse_input(input, &input_success);
        if (input_success) {
            input = after_input;
            continue;
        }
        
        // Try to parse output redirection
        bool output_success = false;
        const char* after_output = parse_output(input, &output_success);
        if (output_success) {
            input = after_output;
            continue;
        }
        
        // Try to parse a name (argument)
        bool arg_success = false;
        const char* after_arg = parse_name(input, &arg_success);
        if (arg_success) {
            input = after_arg;
            continue;
        }
        
        // If we can't parse anything, this is a syntax error
        if (prev == input) {
            *success = false;
            return input;
        }
    }
    
    *success = true;
    return input;
}

// Parse command group (atomic (| atomic)*)
const char* parse_cmd_group(const char* input, bool* success) {
    input = skip_whitespace(input);
    
    // Parse first atomic command
    bool atomic_success = false;
    input = parse_atomic(input, &atomic_success);
    
    if (!atomic_success) {
        *success = false;
        return input;
    }
    
    // Parse any number of piped commands
    while (true) {
        input = skip_whitespace(input);
        
        // If not a pipe character, end of command group
        if (*input != '|') {
            break;
        }
        
        input++; // Skip '|'
        
        // Parse next atomic command after pipe
        bool next_atomic_success = false;
        const char* next = parse_atomic(input, &next_atomic_success);
        
        if (!next_atomic_success) {
            *success = false;
            return input;
        }
        
        input = next;
    }
    
    *success = true;
    return input;
}

// Parse shell command (cmd_group (& | ;) cmd_group)* &?)
const char* parse_shell_cmd(const char* input, bool* success) {
    input = skip_whitespace(input);
    
    // Parse first command group
    bool cmd_group_success = false;
    input = parse_cmd_group(input, &cmd_group_success);
    
    if (!cmd_group_success) {
        *success = false;
        return input;
    }
    
    // Parse any number of command groups separated by & or ;
    while (true) {
        input = skip_whitespace(input);
        
        if (!*input) {
            break;  // End of input, successful parse
        }
        
        // Check for command separators
        if (*input == '&' || *input == ';') {
            char separator = *input;
            input++; // Skip separator
            
            // If & is followed by end of input, it's a background process indicator
            if (separator == '&' && (!*input || is_whitespace(*input))) {
                input = skip_whitespace(input);
                break;
            }
            
            // Parse next command group
            bool next_cmd_group_success = false;
            const char* next = parse_cmd_group(input, &next_cmd_group_success);
            
            if (!next_cmd_group_success) {
                *success = false;
                return input;
            }
            
            input = next;
        } else {
            // If not a separator or end of input, this is unexpected
            *success = false;
            return input;
        }
    }
    
    // Check for trailing &
    input = skip_whitespace(input);
    if (*input == '&') {
        input++;
        input = skip_whitespace(input);
    }
    
    // If we've consumed all input, it's a valid command
    *success = !*input;
    return input;
}

// Main parsing function
bool parse_command(const char *input) {
    if (!input) return false;
    
    // Skip leading whitespace
    input = skip_whitespace(input);
    
    // Empty input is valid
    if (!*input) return true;
    
    bool success = false;
    const char* end = parse_shell_cmd(input, &success);
    
    // Make sure we consumed all input and parsing was successful
    if (success && end) {
        end = skip_whitespace(end);
        success = (*end == '\0');  // Should be at end of string
    }
    
    return success;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


