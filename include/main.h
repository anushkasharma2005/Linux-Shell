/////////////////////////////////////////////////////  LLM GENERATED /////////////////////////////////////////////////
#ifndef MAIN_H
#define MAIN_H

#include "headers.h"


void set_home_directory();
void set_username();
void set_system_name(); 


// Global home directory for this shell (set to the PWD where shell.out starts)
extern char *home;
extern char *username; // this will contain the username of the user running the shell
extern char *system_name; // this will contain the name of the system running the shell 
#endif


