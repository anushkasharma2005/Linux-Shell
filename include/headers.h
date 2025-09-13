// all the headers that I'm using: C POSIX library headers and functions.

#ifndef  HEADERS_H
#define HEADERS_H

#define _POSIX_C_SOURCE 200809L   // this defines the POSIX version and PATH_MAX. 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>  // For getcwd() and chdir()
#include <errno.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <signal.h>
// #include <netdb.h>   
#include <sys/wait.h>
#include <pwd.h>      // For getpwuid() to get username
#include <sys/types.h> // For getuid() to get user ID
#include <string.h>   // For strcmp()
#include <errno.h>
#include <grp.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <dirent.h> 
#include <termios.h>
#include <ctype.h>


//colors for better readability

#define ANSI_COLOR_RESET    "\x1b[0;0m"
#define ANSI_COLOR_BOLD     "\x1b[0;1m"
#define ANSI_COLOR_DIM      "\x1b[0;2m"
#define ANSI_COLOR_RED      "\x1b[0;31m"
#define ANSI_COLOR_GREEN    "\x1b[0;32m"
#define ANSI_COLOR_YELLOW   "\x1b[0;33m"
#define ANSI_COLOR_BLUE     "\x1b[0;34m"
#define ANSI_COLOR_MAGENTA  "\x1b[0;35m"
#define ANSI_COLOR_CYAN     "\x1b[0;36m"
#define ANSI_COLOR_WHITE    "\x1b[0;37m"
#define ANSI_CLEAR_SCREEN   "\x1b[2J\x1b[H"


typedef unsigned long ulong;

#include "main.h"
#include "io_handle.h"
#include "hop.h"
#include "reveal.h"
#include "ext_command_exec.h"
#include "log.h"
#include "redirection.h"
#include "pipeline.h"
#include "seq_execution.h"


#endif