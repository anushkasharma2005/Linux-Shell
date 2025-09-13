/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef IO_HANDLE_H
#define IO_HANDLE_H

#include "headers.h"



void print_prompt(); // Print the shell prompt
char *read_input_line(void); // this function will read the input from stdin 
char **split_args(char *input_line, int *argc_out); // this function will split the input line into arguments
bool get_pwd(char *buf, size_t buflen);   //  this function gets the current working directory. Returns true on success.

// Parse the input command based on the grammar
bool parse_command(const char *input);

#endif /* IO_HANDLE_H */