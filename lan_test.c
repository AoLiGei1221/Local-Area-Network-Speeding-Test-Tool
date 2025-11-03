#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
// gcc lan_test.c -lm

typedef struct {
    double mean;
    double median;
    double std_dev;
    int packet_count;
    int packet_size;
} PingStats;

int compare_doubles(const double *a, const double *b) {
    return (*a > *b) - (*a < *b);
}

// Function to calculate statistics from the data file
void calculate_ping_stats(const char *filename, PingStats *stats, char *packet_size) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening data file");
        exit(1);
    }

    double values[1000]; // Assume max 1000 packets; adjust as needed
    int count = 0;
    double sum = 0, sum_of_squares = 0;

    int index, ps = atoi(packet_size);
    double rtt;

    // Read data from the file
    while (fscanf(file, "%d %lf", &index, &rtt) == 2) {
        values[count] = rtt;
        sum += rtt;
        sum_of_squares += rtt * rtt;
        stats -> packet_size = ps; // Assuming all packets have the same size
        count++;
    }

    fclose(file);

    if (count == 0) {
        fprintf(stderr, "No data found in file.\n");
        exit(1);
    }

    // Calculate mean and standard deviation
    stats->mean = sum / count;
    stats->std_dev = sqrt((sum_of_squares / count) - (stats->mean * stats->mean));
    stats->packet_count = count;

    // Calculate median
    qsort(values, count, sizeof(double), (int (*)(const void *, const void *))compare_doubles);
    stats->median = (count % 2 == 0) ? (values[count / 2 - 1] + values[count / 2]) / 2.0 : values[count / 2];
}

// Function to plot the graph with Gnuplot
void plot_ping_record_graph(const char *data_file, const PingStats *stats) {
    // Open a pipe to Gnuplot
    FILE *gnuplot = popen("gnuplot -persistent", "w");
    if (!gnuplot) {
        perror("Error opening pipe to Gnuplot");
        exit(1);
    }

    // Format subtitle with statistics
    char subtitle[256];
    snprintf(subtitle, sizeof(subtitle),
             "Mean: %.2f ms, Median: %.2f ms, Std Dev: %.2f ms, Packets: %d, Each Size: %d bytes",
             stats->mean, stats->median, stats->std_dev, stats->packet_count, stats->packet_size);

    // Send Gnuplot commands
    fprintf(gnuplot, "set title 'RTT vs. Index'\n");
    fprintf(gnuplot, "set xlabel 'Index'\n");
    fprintf(gnuplot, "set ylabel 'RTT (ms)'\n");
    fprintf(gnuplot, "set grid\n");

    // Adjust margins to make room for the subtitle
    fprintf(gnuplot, "set tmargin 2\n"); // Add extra space at the top
    fprintf(gnuplot, "set label '%s' at screen 0.5, screen 0.95 center\n", subtitle); // Position subtitle slightly higher

    fprintf(gnuplot, "set style data linespoints\n"); // Line with points

    // Define a custom style for the mean line
    fprintf(gnuplot, "set style line 1 lt 2 lc rgb 'blue' lw 2 dt 2\n"); // Dashed blue line

    // Plot RTT data and the mean line
    fprintf(gnuplot, "plot '%s' using 1:2 title 'RTT' with linespoints, %f title 'Mean RTT' with lines ls 1\n",
            data_file, stats->mean);

    // Close the pipe to Gnuplot
    fflush(gnuplot);
    pclose(gnuplot);
}

// Function to create a temporary file with the first 3000 records
void create_subset_file(const char *original_file, const char *subset_file, int max_records) {
    FILE *input = fopen(original_file, "r");
    if (!input) {
        perror("Error opening input file");
        exit(1);
    }

    FILE *output = fopen(subset_file, "w");
    if (!output) {
        perror("Error creating subset file");
        fclose(input);
        exit(1);
    }

    char line[256];
    int count = 0;

    // Copy only the first `max_records` lines
    while (fgets(line, sizeof(line), input) && count < max_records) {
        fputs(line, output);
        count++;
    }

    fclose(input);
    fclose(output);
}

// Function to plot RTT data using Gnuplot
void plot_tcp_rtt_graph(const char *data_file) {
    // Open a pipe to Gnuplot
    FILE *gnuplot = popen("gnuplot -persistent", "w");
    if (!gnuplot) {
        perror("Error opening pipe to Gnuplot");
        exit(1);
    }

    // Gnuplot commands to customize the plot
    fprintf(gnuplot, "set title 'RTT vs. Index (First 3000 Records)'\n");
    fprintf(gnuplot, "set xlabel 'Index'\n");
    fprintf(gnuplot, "set ylabel 'RTT (ms)'\n");
    fprintf(gnuplot, "set grid\n");
    fprintf(gnuplot, "set tmargin 2\n"); // Add extra space at the top
    fprintf(gnuplot, "set style data linespoints\n");
    fprintf(gnuplot, "set style line 1 lw 0.5\n"); // Set line width to be thinner

    // Plot the data
    fprintf(gnuplot, "plot '%s' using 1:2 title 'RTT' with linespoints ls 1\n", data_file);

    // Close the pipe to Gnuplot
    fflush(gnuplot);
    pclose(gnuplot);
}


void run_make(const char *folder) {
    char command[256];
    snprintf(command, sizeof(command), "make -C %s", folder);  // Run `make` in the specified folder
    printf("make command: ========> %s\n", command);
    printf("Building in folder: %s\n", folder);

    char make_clean_command[256];
    snprintf(make_clean_command, sizeof(make_clean_command), "make clean -C %s", folder); 
    if (system(make_clean_command) != 0) {
        fprintf(stderr, "Error cleaning build directory\n");
        exit(1);
    }
    if (system(command) != 0) {
        fprintf(stderr, "Error occurred while running make in %s\n", folder);
        exit(1);
    }
}

void run_ping_test(char *packets_num, char *packets_size, char *packets_interval, char *ip) {
    const char *folder = "Ping";
    const char *binary_name = "main";

    run_make(folder);  // Build the binary using the folder's Makefile

    char command[256];
    snprintf(command, sizeof(command), "./%s/%s", folder, binary_name);

    if (packets_num) {
        strcat(command, " --packets_num=");
        strcat(command, packets_num);
    }
    if (packets_size) {
        strcat(command, " --packets_size=");
        strcat(command, packets_size);
    }
    if (packets_interval) {
        strcat(command, " --packets_interval=");
        strcat(command, packets_interval);
    }
    if (ip) {
        strcat(command, " --ip=");
        strcat(command, ip);
    }

    printf("Executing with this command: =======> %s\n", command);
    if (system(command) != 0) {
        fprintf(stderr, "Error occurred while running PING_TEST\n");
        exit(1);
    }

    PingStats stats;
    calculate_ping_stats("ping_record.txt", &stats, packets_size);

    // Plot the graph with statistics
    plot_ping_record_graph("ping_record.txt", &stats);
}

void run_tcp_test(char *dst_ip, char *dst_port, char*src_port, char *packets_size, char *mode, char *duration) {
    const char *folder = "TCP";
    const char *binary_name = "TCP_TEST";
    run_make(folder);
    char command[256];
    snprintf(command, sizeof(command), "./%s/%s", folder, binary_name);
    
    if (dst_ip) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -d %s", dst_ip);
    }
    if (dst_port) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -p %s", dst_port);
    }
    //optional
    if (src_port) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -s %s", src_port);
    }
    if (packets_size) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -z %s", packets_size);
    }
    if (mode) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -v %s", mode);
    }
    if (duration) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -t %s", duration);
    }

    if (system(command) != 0) {
        fprintf(stderr, "Error occurred while running TCP_TEST\n");
        exit(1);
    }

    if(!mode || !strcmp(mode, "SAW")) {
        const char *original_file = "tcprtt_saw.txt"; // Original data file
        const char *subset_file = "subset_tcprtt_saw.txt"; // Temporary file with subset
        const int max_records = 3000;
        create_subset_file(original_file, subset_file, max_records);
        plot_tcp_rtt_graph(subset_file);
    }
}

void run_udp_test(char *src_port, char *dst_ip, char *dst_port, char *packet_size, char *rate, char *duration) {
    const char *folder = "UDP";
    const char *binary_name = "UDP_TEST";
    run_make(folder);
    char command[256];
    snprintf(command, sizeof(command), "./%s/%s", folder, binary_name);

    if (dst_ip) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -d %s", dst_ip);
    }
    if (dst_port) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -p %s", dst_port);
    }
    // optional
    if (src_port) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -s %s", src_port);
    }
    if (rate) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -r %s", rate);
    }
    if (duration) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -t %s", duration);
    }
    if (packet_size) {
        snprintf(command + strlen(command), sizeof(command) - strlen(command), " -z %s", packet_size);
    }


    printf("Executing with this command: =======> %s\n", command);
    if (system(command) != 0) {
        fprintf(stderr, "Error occurred while running UDP_TEST\n");
        exit(1);
    }
}

void run_ftp_test(char *dest_ip, char *dest_port) {
    const char *folder = "FTP";
    const char *binary_name = "client";

    run_make(folder);
    char command[256];
    snprintf(command, sizeof(command), "./%s/%s", folder, binary_name);
    strcat(command, " ");
    strcat(command, dest_ip);
    strcat(command, " ");
    strcat(command, dest_port);
    printf("Executing with this command: =======> %s\n", command);
    if (system(command) != 0) {
        fprintf(stderr, "Error occurred while running ftp's client\n");
        exit(1);
    }
}

int main(int argc, char *argv[]) {
    char *test = NULL;
    char *packets_num = NULL;
    char *packets_size = NULL;
    char *packets_interval = NULL;
    char *ip = NULL;
    char *src_port = NULL;
    char *dst_ip = NULL;
    char *dst_port = NULL;
    char *rate = NULL;
    char *duration = NULL;
    char *mode = NULL;

    // Your original parsing code
    for (int i = 1; i < argc; i++) {
        if (strstr(argv[i], "--test=") != NULL) {
            test = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--packets_num=") != NULL || strstr(argv[i], "-num=") != NULL) {
            packets_num = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--packets_size=") != NULL || strstr(argv[i], "-size=") != NULL) {
            packets_size = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--packets_interval=") != NULL || strstr(argv[i], "-i=") != NULL) {
            packets_interval = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--ip=") != NULL) {
            ip = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--src_port=") != NULL || strstr(argv[i], "-src_p=") != NULL) {
            src_port = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--dst_ip=") != NULL || strstr(argv[i], "-dst_i=") != NULL) {
            dst_ip = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--dst_port=") != NULL || strstr(argv[i], "-dst_p=") != NULL) {
            dst_port = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--rate=") != NULL) {
            rate = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--duration=") != NULL || strstr(argv[i], "-dur=") != NULL) {
            duration = strchr(argv[i], '=') + 1;
            continue;
        }
        else if (strstr(argv[i], "--mode=") != NULL || strstr(argv[i], "-m=") != NULL) {
            mode = strchr(argv[i], '=') + 1;
            continue;
        }
        else {
            fprintf(stderr, "Unknown argument: %s\n", argv[i]);
            fprintf(stderr, "Usage: %s --test=[ping|udp] [options]\n", argv[0]);
            exit(1);
        }
    }

    if (!test) {
        fprintf(stderr, "Error: -t (test type) is required\n");
        exit(1);
    }

    if (!strcmp(test, "ping")) {
        if (!ip) {
            fprintf(stderr, "Error: -p (IP address) is required for ping test\n");
            exit(1);
        }
        run_ping_test(packets_num, packets_size, packets_interval, ip);
    } 
    else if (!strcmp(test, "udp")) {
        if (!dst_ip || !dst_port) {
            fprintf(stderr, "Error: Destination IP (-d) and Destination Port (-p) are required for UDP test.\n");
            exit(1);
        }
        run_udp_test(src_port, dst_ip, dst_port, packets_size, rate, duration);
    }
    else if (!strcmp(test, "tcp")) {
        if(!dst_ip || !dst_port) {
            fprintf(stderr, "Invalid test type specified. Use either 'ping' or 'udp'.\n");
            exit(1);
        }
        run_tcp_test(dst_ip, dst_port,src_port, packets_size, mode, duration);
    }
    else if (!strcmp(test, "ftp")) {
        if (!dst_ip || !dst_port) {
            fprintf(stderr, "Error: Destination IP (-d) and Destination Port (-p) are required for UDP test.\n");
            exit(1);
        }
        run_ftp_test(dst_ip, dst_port);
    }
    return 0;
}
