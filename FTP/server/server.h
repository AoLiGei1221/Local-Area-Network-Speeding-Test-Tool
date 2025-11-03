#ifndef SERVER_H
#define SERVER_H

#include <stdio.h>
#include <string.h>
#include <arpa/inet.h> 
#include <time.h>
#include <dirent.h> 
#include <stdbool.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sendfile.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>

// Function prototypes
void* ConnectionHandler(void* socket_desc);
char* GetFilenameFromRequest(char* request);
bool SendFileOverSocket(int socket_desc, char* file_name);
void listClientFiles(char* server_response);
void* UploadHandler(int socket, char* file_name);
double calculateBandwidth(struct timespec start, struct timespec end, size_t total_bytes_sent);

#endif
