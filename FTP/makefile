# Compiler and flags
CC = gcc
CFLAGS = -Wall -g
LDFLAGS = -lpthread -lm

# Targets
TARGET = client
SRC = client.c
OBJ = $(SRC:.c=.o)

# Default target
all: $(TARGET)

# Build the client executable
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ) $(LDFLAGS)

# Compile source files into object files
client.o: client.c client.h
	$(CC) $(CFLAGS) -c client.c -o client.o
	
# Clean up build files and specific *.txt files
clean:
	rm -f $(OBJ) $(TARGET) $(shell find . -maxdepth 1 -type f -name "*.txt" ! -name "test.txt")
