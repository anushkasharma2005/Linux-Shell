#include "headers.h"


//////////////////////////////////////////////////////////// part A.1 //////////////////////////////////////////////////////////

void print_prompt() {
    // this function will print the shell prompt  eg: <username@hostname:path> ,   etc. 

	char cwd[PATH_MAX];                  
	const char *display_path = NULL;                // This will hold the path to be displayed in the prompt


	if (get_pwd(cwd, sizeof(cwd))) {
		size_t home_length = 0; 
		
		if(home){
			home_length = strlen(home);  // home_length stores the length of the home directory it is needed because cwd may be subdirectory of home
		}

		if (home && strncmp(cwd, home, home_length) == 0) {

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


	fprintf(stdout, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s ", 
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




