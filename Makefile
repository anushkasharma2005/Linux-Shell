CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm

all: shell.out   # all is the default rule. It'll will ask make to look at shell.out rule

shell.out: main.o helper.o     # this rule will create the final executable
	$(CC) $(CFLAGS) main.o helper.o -o shell.out

main.o: main.c helper.h     # this rule will tell the compiler how to create main.o
	$(CC) $(CFLAGS) -c main.c

helper.o: helper.c helper.h  # this rule will tell the compiler how to create helper.o
	$(CC) $(CFLAGS) -c helper.c

clean: 1010     ## this is a standard thats why added this
	rm -f *.o shell.out