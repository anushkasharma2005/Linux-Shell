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


//colors for better readability - removed for testing

#define ANSI_COLOR_RESET    ""
#define ANSI_COLOR_BOLD     ""
#define ANSI_COLOR_DIM      ""
#define ANSI_COLOR_RED      ""
#define ANSI_COLOR_GREEN    ""
#define ANSI_COLOR_YELLOW   ""
#define ANSI_COLOR_BLUE     ""
#define ANSI_COLOR_MAGENTA  ""
#define ANSI_COLOR_CYAN     ""
#define ANSI_COLOR_WHITE    ""
#define ANSI_CLEAR_SCREEN   ""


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
#include "background.h"
#include "activities.h"
#include "ping.h"


#endif