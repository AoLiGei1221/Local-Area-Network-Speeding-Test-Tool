# Compiler and flags
CC = gcc
CFLAGS = -Wall -g
LDFLAGS = -lpthread -lm

# Targets
TARGET = server
SRC = server.c
OBJ = $(SRC:.c=.o)

# Default target
all: $(TARGET)

# Build the server executable
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ) $(LDFLAGS)

# Compile source files into object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build files and specific *.txt files
clean:
	rm -f $(OBJ) $(TARGET) $(shell find . -maxdepth 1 -type f -name "*.txt" ! -name "ex.txt")
