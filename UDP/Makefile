# Compiler and flags
CC = gcc
CFLAGS = -Wall -pthread
LNFLAG = -lncurses

# Directories
OUTPUT_DIR = outputs
SERVER_DIR = server
LIBS_DIR = libs

# Targets
MAIN_TARGET = UDP_TEST
SERVER_TARGET = UDP_SERVER

# Object files
MAIN_OBJS = $(OUTPUT_DIR)/main.o $(OUTPUT_DIR)/udp_helpers.o $(OUTPUT_DIR)/cJSON.o
SERVER_OBJS = $(OUTPUT_DIR)/server.o $(OUTPUT_DIR)/cJSON.o

.PHONY: all clean

# Default target
all: $(MAIN_TARGET) $(SERVER_TARGET)

# Create output directory if it doesn't exist
$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

# Main binary target
$(MAIN_TARGET): $(MAIN_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LNFLAG)

# UDP_SERVER binary target
$(SERVER_TARGET): $(SERVER_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

# Compile main.c
$(OUTPUT_DIR)/main.o: main.c udp_helpers.h $(LIBS_DIR)/cJSON.h | $(OUTPUT_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile udp_helpers.c
$(OUTPUT_DIR)/udp_helpers.o: udp_helpers.c udp_helpers.h | $(OUTPUT_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile cJSON.c
$(OUTPUT_DIR)/cJSON.o: $(LIBS_DIR)/cJSON.c $(LIBS_DIR)/cJSON.h | $(OUTPUT_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile server.c
$(OUTPUT_DIR)/server.o: $(SERVER_DIR)/server.c $(LIBS_DIR)/cJSON.h | $(OUTPUT_DIR)
	$(CC) $(CFLAGS) -I$(LIBS_DIR) -c $< -o $@

# Clean up generated files
clean:
	rm -f $(MAIN_TARGET) $(SERVER_TARGET) $(MAIN_OBJS) $(SERVER_OBJS)



