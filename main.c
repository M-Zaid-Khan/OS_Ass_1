#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>

#define MESSAGES 1000000  // number of integers to send

double get_time_in_seconds() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

int main(void) {
    int p2c[2]; // pipe: parent -> child
    int c2p[2]; // pipe: child -> parent

    if (pipe(p2c) == -1 || pipe(c2p) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // --- Child process ---
        close(p2c[1]); // close write end (parent -> child)
        close(c2p[0]); // close read end (child -> parent)

        int value;
        for (int i = 0; i < MESSAGES; i++) {
            if (read(p2c[0], &value, sizeof(value)) != sizeof(value)) {
                perror("child read");
                exit(1);
            }
            // echo back to parent
            if (write(c2p[1], &value, sizeof(value)) != sizeof(value)) {
                perror("child write");
                exit(1);
            }
        }

        close(p2c[0]);
        close(c2p[1]);
        _exit(0);
    } else {
        // --- Parent process ---
        close(p2c[0]); // close read end (parent -> child)
        close(c2p[1]); // close write end (child -> parent)

        double start = get_time_in_seconds();

        int value = 123;
        int echo;
        for (int i = 0; i < MESSAGES; i++) {
            if (write(p2c[1], &value, sizeof(value)) != sizeof(value)) {
                perror("parent write");
                exit(1);
            }
            if (read(c2p[0], &echo, sizeof(echo)) != sizeof(echo)) {
                perror("parent read");
                exit(1);
            }
        }

        double end = get_time_in_seconds();
        double total_time = end - start;

        // Metrics
        double requests_per_sec = MESSAGES / total_time;
        double avg_roundtrip_delay = total_time / MESSAGES;
        double one_way_time = avg_roundtrip_delay / 2;

        printf("Total messages: %d\n", MESSAGES);
        printf("Total time: %.6f seconds\n", total_time);
        printf("Requests per second: %.2f\n", requests_per_sec);
        printf("Average roundtrip delay: %.9f seconds\n", avg_roundtrip_delay);
        printf("Average one-way forwarding time: %.9f seconds\n", one_way_time);

        close(p2c[1]);
        close(c2p[0]);
        wait(NULL);
    }

    return 0;
}
