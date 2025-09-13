############################################################  LLM Genrated ##########################################################

CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm -Iinclude
LDFLAGS =

SRC_DIR = src
OBJ_DIR = build

SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/io_handle.c $(SRC_DIR)/hop.c $(SRC_DIR)/reveal.c  $(SRC_DIR)/ext_command_exec.c  $(SRC_DIR)/log.c $(SRC_DIR)/redirection.c $(SRC_DIR)/pipeline.c $(SRC_DIR)/seq_execution.c $(SRC_DIR)/background.c $(SRC_DIR)/activities.c $(SRC_DIR)/ping.c
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

all: shell.out

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

shell.out: $(OBJ_DIR) $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c include/%.h | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) shell.out


#####################################################################################################################################


