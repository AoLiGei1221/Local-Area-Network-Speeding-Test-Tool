CC=gcc
CFLAGS=-Wall -pthread

# Object files
OBJS=main.o sendpackets.o net_protocol.o helper.o

# Program's name
PROGRAM=main

# Default target
all: $(PROGRAM)

$(PROGRAM): $(OBJS)
	$(CC) $(CFLAGS) -o $(PROGRAM) $(OBJS) -lm   # Add -lm here for the math library

main.o: main.c
	$(CC) $(CFLAGS) -c main.c

sendpackets.o: sendpackets.c net_protocol.h
	$(CC) $(CFLAGS) -c sendpackets.c

net_protocol.o: net_protocol.c net_protocol.h
	$(CC) $(CFLAGS) -c net_protocol.c

helper.o: helper.c helper.h
	$(CC) $(CFLAGS) -c helper.c

# Clean up generated files
.PHONY: clean
clean:
	rm -f $(OBJS) $(PROGRAM)

.PHONY: help
help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  all    - Build the main executable (default target)"
	@echo "  clean  - Remove all generated files"
	@echo "  help   - Display this help message"
	@echo ""
	@echo "Variables:"
	@echo "  CC      - The C compiler to use (default: gcc)"
	@echo "  CFLAGS  - Compiler flags to use (default: -Wall -pthread)"
