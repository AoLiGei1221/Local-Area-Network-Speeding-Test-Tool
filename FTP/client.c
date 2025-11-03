#include "client.h"

// Variable definitions
struct Map idxWithFile[1000];
struct Map localIdxWith_File[1000];

void listClientFiles() {
	DIR *d;
	struct dirent *dir;
	d = opendir(".");
	if (d) {
	int count = 1;
	while ((dir = readdir(d)) != NULL) {
		if (dir->d_type == DT_REG) {
		printf("%d. %s\n", count, dir->d_name);
		localIdxWith_File[count - 1].key = count;
		strcpy(localIdxWith_File[count - 1].val, dir->d_name);

		count++;
		}
	}
	closedir(d);
	}
}

void printAndMakedir(char* str){
	char *pch;
	pch = strtok (str," ");
	int count = 1;
	memset(idxWithFile, 0, sizeof(idxWithFile));
	while (pch != NULL) {
		printf ("%d. %s\n",count, pch);
		idxWithFile[count - 1].key = count;
		strcpy(idxWithFile[count - 1].val, pch);
		pch = strtok (NULL, "  ");
		count++;
	}
}

bool SendFileOverSocket(int socket_desc, char* file_name) {
	struct stat obj;
	struct timespec start, end;
	int file_desc, file_size;

	// Get file stats
	if (stat(file_name, &obj) < 0) {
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
	file_size = obj.st_size;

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

	// Calculate elapsed time
	double elapsed_time = (end.tv_sec - start.tv_sec) + 
							(end.tv_nsec - start.tv_nsec) / 1e9;

	// Calculate bandwidth (Mbps)
	double bandwidth_mbps = (total_bytes_sent * 8) / (elapsed_time * 1e6);

	// Print results
	printf("File %s (%d bytes) sent successfully in %.6f seconds.\n", file_name, file_size, elapsed_time);
	printf("Bandwidth: %.2f Mbps\n", bandwidth_mbps);

	// Clean up
	close(file_desc);

	return true;
}

int main(int argc , char **argv) {
	// print the command line arguments error message
	if(argc < 3){
		printf("usage ./client <SERVER_IP> <SERVER_PORT>\n");
		exit(0);
	}

	// read user's input
	char SERVER_IP[100], FILENAME[100];
	strcpy(SERVER_IP, argv[1]);
	int SERVER_PORT = atoi(argv[2]);
	printf("%s %d\n", SERVER_IP, SERVER_PORT);

	// message declaration
	char request_msg[BUFSIZ];
	char reply_msg[BUFSIZ];

	// Variables for the file being received
	int	file_size, file_desc;
	
	printf("======================Create Raw Socket==================\n");
	int socket_desc = socket(AF_INET, SOCK_STREAM, 0);
	if (socket_desc == -1) {
		perror("Could not create socket");
		return 1;
	}

    printf("======================Setup Raw Socket==================\n");
	struct sockaddr_in server;
	memset(&server, 0, sizeof(server));
	server.sin_addr.s_addr = inet_addr(SERVER_IP);  // IP address of the server
	server.sin_family = AF_INET;
	server.sin_port = htons(SERVER_PORT);

	printf("======================connect to the server==================\n");
	if (connect(socket_desc, (struct sockaddr *)&server, sizeof(server)) < 0) {
		perror("Connection failed");
		close(socket_desc);
		return 1;
	}

	printf("Connection successfully established with the FTP server\n");

	while(true) {
		printf("FTP >>> ");
		scanf ("%[^\n]%*c", request_msg);
		bzero(reply_msg, sizeof(reply_msg));

		if(!strncmp(request_msg, "ls ", 3)) {
			char *file_name = request_msg + 3;
			if (strcmp(file_name, "client") == 0)
				listClientFiles();
			else if (strcmp(file_name, "server") == 0) {
				write(socket_desc, request_msg, strlen(request_msg));
				recv(socket_desc, reply_msg, sizeof(reply_msg), 0);
				printAndMakedir(reply_msg);
			} 
			else 
				fprintf(stderr, "Unknown target =>>> %s\n", file_name);
		}
		else if (!strncmp(request_msg, "d", 1)) {
			char* str = strchr(request_msg, ' ');
			printf("**** The download request is %s\n", str);
			int index = atoi(str + 1);

			strcpy(FILENAME, idxWithFile[index - 1].val);
			strcpy(request_msg, "Get ");
			strcat(request_msg, FILENAME);

			write(socket_desc, request_msg, strlen(request_msg));
			recv(socket_desc, reply_msg, 2, 0);

			if (!strcmp(reply_msg, "OK")) {
				recv(socket_desc, &file_size, sizeof(int), 0);
				file_desc = open(FILENAME, O_CREAT | O_EXCL | O_WRONLY, 0666);
				if (file_desc < 0) {
					perror("open");
					return 1;
				}

				// Allocate buffer for blocks
				char buffer[1024]; // Match the block size used on the server
				size_t total_bytes_received = 0;
				ssize_t bytes_received;

				// Receive file blocks
				while (total_bytes_received < file_size) {
					bytes_received = recv(socket_desc, buffer, sizeof(buffer), 0);
					if (bytes_received <= 0) {
						perror("recv");
						close(file_desc);
						return 1;
					}

					// Write received data to the file
					write(file_desc, buffer, bytes_received);
					total_bytes_received += bytes_received;
				}

				printf("FTP > File %s downloaded successfully (%zu bytes received)\n", FILENAME, total_bytes_received);
				close(file_desc);
			}
			else {
				fprintf(stderr, "That is a bad request\n");
			}
			bzero(FILENAME, sizeof(FILENAME));

		}
		// upload files into server
		else if(request_msg[0] == 'u'){
			char* str = strchr(request_msg, ' ');
			int index = atoi(str + 1);

			strcpy(FILENAME, localIdxWith_File[index - 1].val);
			strcpy(request_msg, "u ");
			strcat(request_msg, FILENAME);

			write(socket_desc, request_msg, strlen(request_msg));
			SendFileOverSocket(socket_desc, FILENAME);
		}
		else if (!strncmp(request_msg, "bye", 3)) {
			printf("Closing the connection\n");
			close(socket_desc);
			return 0;
		}

	}
	return 0;
}
