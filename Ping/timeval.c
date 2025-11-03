#include <stdio.h>
#include <sys/time.h>

enum { US_PER_SECOND = 1000000 };

// Function to calculate the difference between two timevals
struct timeval sub_timeval(struct timeval t1, struct timeval t2)
{
    struct timeval td;
    td.tv_usec = t2.tv_usec - t1.tv_usec;
    td.tv_sec = t2.tv_sec - t1.tv_sec;

    // Adjust for negative microseconds
    if (td.tv_sec > 0 && td.tv_usec < 0)
    {
        td.tv_usec += US_PER_SECOND;
        td.tv_sec--;
    }
    else if (td.tv_sec < 0 && td.tv_usec > 0)
    {
        td.tv_usec -= US_PER_SECOND;
        td.tv_sec++;
    }

    return td;
}

int main()
{
    // Example inputs: two time values
    struct timeval t1 = {5, 500000};   // 5.5 seconds
    struct timeval t2 = {10, 200000}; // 10.2 seconds

    // Calculate the difference
    struct timeval diff = sub_timeval(t1, t2);

    // Print the result
    printf("Difference: %ld seconds and %ld microseconds\n", diff.tv_sec, diff.tv_usec);

    return 0;
}
