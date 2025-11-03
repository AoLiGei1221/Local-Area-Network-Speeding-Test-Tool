#include "server.h"

void listClientFiles(char* server_response) {
    DIR *d;
    struct dirent *dir;
    size_t response_length = strlen(server_response);
    size_t remaining_space = BUFSIZ - response_length - 1; // Assuming BUFSIZ is the maximum buffer size

    d = opendir(".");
    if (d) {
        while ((dir = readdir(d)) != NULL) {
            if (dir->d_type == DT_REG) { // Only regular files
                size_t file_name_length = strlen(dir->d_name);

                // Ensure there is enough space in the buffer
                if (file_name_length + 1 <= remaining_space) { 
                    snprintf(server_response + response_length, remaining_space, "%s ", dir->d_name);
                    response_length += file_name_length + 1;
                    remaining_space -= file_name_length + 1;
                } else {
                    fprintf(stderr, "Buffer is full. Cannot append more files.\n");
                    break;
                }
            }
        }
        closedir(d);
    } else {
        perror("opendir");
    }
}

void *UploadHandler(int socket, char* file_name) {
    int file_size, file_desc;

    // Receive file size from client
    recv(socket, &file_size, sizeof(int), 0);

    printf("Receiving file: %s (%d bytes)\n", file_name, file_size);

    // Open file for writing
    file_desc = open(file_name, O_CREAT | O_EXCL | O_WRONLY, 0666);
    if (file_desc < 0) {
        perror("Failed to open file");
        return NULL;
    }

    // Allocate buffer for blocks
    char buffer[1024]; // Match the block size used on the server
    size_t total_bytes_received = 0;
    ssize_t bytes_received;

    // Receive the file in blocks
    while (total_bytes_received < file_size) {
        bytes_received = recv(socket, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0) {
            perror("recv");
            close(file_desc);
            return NULL;
        }

        // Write received data to the file
        write(file_desc, buffer, bytes_received);
        total_bytes_received += bytes_received;
    }

    printf("\nFile %s received successfully (%zu bytes)\n", file_name, total_bytes_received);

    // Close the file
    close(file_desc);

    return NULL;
}




void *ConnectionHandler(void *socket_desc) {
    int socket = *(int *)socket_desc;
    char server_response[BUFSIZ], client_request[BUFSIZ], file_name[BUFSIZ];
    int file_size, file_desc;

    for(;;) {
        bzero(client_request, sizeof(client_request));
        if (recv(socket, client_request, sizeof(client_request), 0) == 0) {
            return 0;	
        }

        // Clear server response buffer
        bzero(server_response, BUFSIZ);

        //  handle ls command just using index
        if (client_request[0] == 'l' && client_request[1] == 's') {
            listClientFiles(server_response);
            printf("Received ls from client, sending list of files in current dir\n");
            write(socket, server_response, strlen(server_response));
            continue;
        }
        // Handle "u" command: client uploads file to server
        else if (client_request[0] == 'u') {
			printf("Received cleint_request is: %s\n", client_request);
			strcpy(file_name, GetFilenameFromRequest(client_request));
            printf("Received 'u' command, file name is: %s\n", file_name);

            // Receive file size
            if (recv(socket, &file_size, sizeof(int), 0) <= 0) {
                perror("Failed to receive file size");
                continue;
            }

            // Open file for writing
            file_desc = open(file_name, O_CREAT | O_EXCL | O_WRONLY, 0666);
            if (file_desc < 0) {
                perror("open");
                continue;
            }

            // Allocate buffer for blocks
            char buffer[1024]; // Match the block size used on the server
            size_t total_bytes_received = 0;
            ssize_t bytes_received;

            // Receive file blocks
            while (total_bytes_received < file_size) {
                bytes_received = recv(socket, buffer, sizeof(buffer), 0);
                if (bytes_received <= 0) {
                    perror("recv");
                    close(file_desc);
                    continue;
                }

                // Write received data to the file
                write(file_desc, buffer, bytes_received);
                total_bytes_received += bytes_received;
            }

            printf("File %s received successfully (%zu bytes)\n", file_name, total_bytes_received);

            // Close file
            close(file_desc);
            continue;
        }

        // Handle "d" command: download file from server
        strcpy(file_name, GetFilenameFromRequest(client_request));
        printf("Request received: %s\n", client_request);

        // Check if the requested file exists
        if (access(file_name, F_OK) != -1) {
            strcpy(server_response, "OK");
            write(socket, server_response, strlen(server_response));
            SendFileOverSocket(socket, file_name);
        } else {
            strcpy(server_response, "Does Not Exist");
            write(socket, server_response, strlen(server_response));
        }
    }

    free(socket_desc);   
    return 0;
}

char* GetFilenameFromRequest(char* request){
    char *file_name = strchr(request, ' ');
    printf("File name is: ************%s\n", file_name);
    return file_name + 1;
}

bool SendFileOverSocket(int socket_desc, char* file_name) {
    struct stat stat_obj;
    struct timespec start, end;
    int file_desc, file_size;

    // Get file stats
    if (stat(file_name, &stat_obj) < 0) {
        perror("stat");
        return false;
    }

    // Open file
    file_desc = open(file_name, O_RDONLY);
    if (file_desc < 0) {
        perror("open");
        return false;
    }

    // Get file size
    file_size = stat_obj.st_size;

    // Send file size to the socket
    if (send(socket_desc, &file_size, sizeof(int), 0) < 0) {
        perror("send");
        close(file_desc);
        return false;
    }

    // Start timer
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Buffer for file blocks
    char buffer[1024];
    ssize_t bytes_read, bytes_sent;
    size_t total_bytes_sent = 0;

    // Read and send the file in blocks
    while ((bytes_read = read(file_desc, buffer, sizeof(buffer))) > 0) {
        bytes_sent = send(socket_desc, buffer, bytes_read, 0);
        if (bytes_sent < 0) {
            perror("send");
            close(file_desc);
            return false;
        }
        total_bytes_sent += bytes_sent;
    }

    // End timer
    clock_gettime(CLOCK_MONOTONIC, &end);

    // Use helper function to calculate bandwidth and print results
    calculateBandwidth(start, end, total_bytes_sent);

    // Print final success message
    printf("File %s (%d bytes) sent successfully.\n", file_name, file_size);

    // Clean up
    close(file_desc);

    return true;
}

double calculateBandwidth(struct timespec start, struct timespec end, size_t total_bytes_sent) {
    double elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    double bandwidth_mbps = (total_bytes_sent * 8) / (elapsed_time * 1e6);
    printf("Elapsed Time: %.6f seconds\n", elapsed_time);
    printf("Bandwidth: %.2f Mbps\n", bandwidth_mbps);
    return elapsed_time;
}


int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <server_port>\n", argv[0]);
        return 1;
    }
    
    // convert the port number into int
    int SERVER_PORT = atoi(argv[1]);

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        perror("Create socket ERROR");
        return 1;
    }

    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int)) < 0)
        perror("setsockopt failed");

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(SERVER_PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_socket, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        return 1;
    }

    listen(server_socket, 3);

    struct sockaddr_in client;
    int bb = sizeof(struct sockaddr_in);
    int *new_sock, socket_client;
    while ((socket_client = accept(server_socket, (struct sockaddr *)&client, (socklen_t *)&bb))) {
        pthread_t sniffer_thread;
        new_sock = malloc(1);
        *new_sock = socket_client;
        pthread_create(&sniffer_thread, NULL, ConnectionHandler, (void *)new_sock);
        pthread_join(sniffer_thread, NULL);
    }

    if (socket_client < 0) {
        perror("Accept failed");
        return 1;
    }

    return 0;
}
