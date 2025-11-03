# Compiler and flags
CC = gcc
CFLAGS = -Wall -g
LDFLAGS = -lm

# Target executable
TARGET = lan_test

# Source files
SRCS = lan_test.c
OBJS = $(SRCS:.c=.o)

# Default target
all: $(TARGET)

# Build the target executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Compile source files into object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	# Remove object files and the target executable
	rm -f $(OBJS) $(TARGET)

	# Check if there are any .txt files and remove them if they exist
	@if ls *.txt 1> /dev/null 2>&1; then \
		rm -f *.txt; \
		echo "Removed .txt files"; \
	else \
		echo "No .txt files to remove"; \
	fi

# Phony targets
.PHONY: all clean run_ping run_udp
