#ifndef CLIENT_H
#define CLIENT_H

#include <stdio.h>
#include <sys/socket.h> 
#include <arpa/inet.h>
#include <sys/stat.h>
#include <sys/sendfile.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h> 
#include <stdio.h> 
#include <time.h>

#include <stdbool.h>

// Structure definitions
struct Map {
    int key;
    char val[100];
};

// External declarations
extern struct Map indexToFile[1000];
extern struct Map localindexToFile[1000];

// Function prototypes
void listClientFiles();
void printAndMakedir(char* str);
bool SendFileOverSocket(int socket_desc, char* file_name);

#endif // CLIENT_H
