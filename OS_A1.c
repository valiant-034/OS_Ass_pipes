#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/wait.h>

#define NUM_MESSAGES 1000000

int main() {
    int parent_to_child[2]; // Pipe for parent to child
    int child_to_parent[2]; // Pipe for child to parent
    pid_t pid;
    struct timeval start, end;
    double total_time, req_per_sec, roundtrip_time;

    // Create pipes
    if (pipe(parent_to_child) == -1 || pipe(child_to_parent) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    // Record start time
    gettimeofday(&start, NULL);

    // Fork to create child process
    pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) { // Child process
        close(parent_to_child[1]); // Close write end of parent-to-child pipe
        close(child_to_parent[0]); // Close read end of child-to-parent pipe

        int received;
        for (int i = 0; i < NUM_MESSAGES; i++) {
            // Read integer from parent
            if (read(parent_to_child[0], &received, sizeof(int)) != sizeof(int)) {
                perror("child read");
                exit(EXIT_FAILURE);
            }
            // Send integer back to parent (roundtrip)
            if (write(child_to_parent[1], &received, sizeof(int)) != sizeof(int)) {
                perror("child write");
                exit(EXIT_FAILURE);
            }
        }

        close(parent_to_child[0]);
        close(child_to_parent[1]);
        exit(EXIT_SUCCESS);
    } else { // Parent process
        close(parent_to_child[0]); // Close read end of parent-to-child pipe
        close(child_to_parent[1]); // Close write end of child-to-parent pipe

        int value = 42; // Arbitrary integer to send
        for (int i = 0; i < NUM_MESSAGES; i++) {
            // Write integer to child
            if (write(parent_to_child[1], &value, sizeof(int)) != sizeof(int)) {
                perror("parent write");
                exit(EXIT_FAILURE);
            }
            // Read response from child (roundtrip)
            if (read(child_to_parent[0], &value, sizeof(int)) != sizeof(int)) {
                perror("parent read");
                exit(EXIT_FAILURE);
            }
        }

        // Record end time
        gettimeofday(&end, NULL);

        // Close pipes
        close(parent_to_child[1]);
        close(child_to_parent[0]);

        // Wait for child to finish
        wait(NULL);

        // Calculate metrics
        total_time = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
        req_per_sec = NUM_MESSAGES / total_time;
        roundtrip_time = total_time / NUM_MESSAGES;

        // Print results
        printf("Total time: %.6f seconds\n", total_time);
        printf("Requests per second: %.2f\n", req_per_sec);
        printf("Average roundtrip time per message: %.9f seconds\n", roundtrip_time);
    }

    return 0;
}