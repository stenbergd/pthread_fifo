# Makefile for pthread_fifo library and examples

# Compiler and flags
CC			:= gcc
AR			:= ar
#DEBUGGER	:= gdb
LINKER		:= $(CC)
#PROFILING	:= valgrind

# Directories
SRC_DIR		:= src
INC_DIR 	:= inc
BUILD_DIR 	:= build
LIB_DIR		:= lib

# Library
LIB_NAME 	:= libpthread_fifo.a
LIBRARY 	:= $(LIB_DIR)/$(LIB_NAME)

# Flags
CFLAGS		:= -Wall -Wextra -Wpedantic -O0 -g0 # -Werror
CPPFLAGS 	:= -I$(INC_DIR)
LDFLAGS 	:= -ldl -lm -lpthread
LDLIBS  	:= -pthread

# Source files
SOURCES		:= $(wildcard $(SRC_DIR)/*.c)
OBJECTS 	:= $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
EXAMPLES 	:= $(wildcard examples/*.c)

# Default target
all: $(LIBRARY)

# Build static library
$(LIBRARY): $(OBJECTS) | $(LIB_DIR)
	$(AR) rcs $@ $^

# Compile source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Create build directories
$(BUILD_DIR):
	mkdir -p $@

$(LIB_DIR):
	mkdir -p $@

examples: $(LIBRARY)
	@for example in $(EXAMPLES); do \
		name=$$(basename $$example .c); \
		$(CC) $(CPPFLAGS) $(CFLAGS) $$example \
			-L$(LIB_DIR) -lpthread_fifo $(LDLIBS) \
			-o $(BUILD_DIR)/$$name || exit 1; \
	done

# Clean generated files
clean:
	rm -rf $(BUILD_DIR) $(LIB_DIR)

help:
	@echo "Usage: make [target]"
	@echo "Targets:"
	@echo "  all     - Build the pthread_fifo library"
	@echo "  examples - Build the example programs"
	@echo "  clean   - Remove build artifacts"
	@echo "  help    - Display this help message"

.PHONY: all examples clean help