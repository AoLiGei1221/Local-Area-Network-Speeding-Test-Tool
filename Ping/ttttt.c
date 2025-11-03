#include <stdio.h>
#include <stdlib.h>

typedef struct {
    double min;
    double max;
    double sum;
    int count;
} Stats;

void init_stats(Stats *stats, double first_value) {
    stats->min = first_value;
    stats->max = first_value;
    stats->sum = first_value;
    stats->count = 1;
}

void update_stats(Stats *stats, double value) {
    if (value < stats->min) stats->min = value;
    if (value > stats->max) stats->max = value;
    stats->sum += value;
    stats->count++;
}

void display_stats(const Stats *stats) {
    if (stats->count > 0) {
        double average = stats->sum / stats->count;
        printf("Min: %f\nMax: %f\nAverage: %f\n", stats->min, stats->max, average);
    } else {
        printf("No valid data found.\n");
    }
}

int main() {
    FILE *file = fopen("data.txt", "r");
    if (!file) {
        perror("Failed to open file");
        return EXIT_FAILURE;
    }

    double first_value;
    if (fscanf(file, "%*d %lf", &first_value) != 1) {
        printf("File is empty or contains invalid data.\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    Stats stats;
    init_stats(&stats, first_value);

    double value;
    while (fscanf(file, "%*d %lf", &value) == 1) {
        update_stats(&stats, value);
    }

    fclose(file);

    display_stats(&stats);

    return EXIT_SUCCESS;
}
