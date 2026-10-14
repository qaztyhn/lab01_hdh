
#include "kernel/types.h"
#include "user/user.h"

void filter(int read_fd);

int main(void) {
    // Create the initial pipe to send numbers to the first filter process
    int first_pipe[2];

    if (pipe(first_pipe) == -1) {
        fprintf(2, "primes: cannot create first pipe\n");
        exit(1);
    }

    int read_fd = first_pipe[0];
    int write_fd = first_pipe[1];

    // Fork a child process to start the filtering pipeline
    int fork_result = fork();

    if (fork_result == -1) {
        fprintf(2, "primes: cannot create child process\n");

        close(read_fd);
        close(write_fd);
        exit(1);

    } else if (fork_result == 0) {
        // Child only reads from the initial pipe
        close(write_fd);

        filter(read_fd);
        exit(0);

    } else {
        // Parent only writes numbers to the initial pipe
        int failed = 0;

        close(read_fd);

        // Send all integers from 2 to 280
        for (int number = 2; number <= 280; number++) {
            int bytes_sent =
                write(write_fd, &number, sizeof(number));

            if (bytes_sent != sizeof(number)) {
                fprintf(2, "primes: cannot send number\n");
                failed = 1;
                break;
            }
        }

        // Close the pipe to signal EOF to the first filter process
        close(write_fd);

        // Wait for the filtering pipeline even if sending failed
        int status;
        int child_pid = wait(&status);

        if (child_pid == -1) {
            fprintf(2, "primes: cannot wait for child process\n");
            failed = 1;
        } else if (status != 0) {
            fprintf(2, "primes: child process failed\n");
            failed = 1;
        }

        if (failed) {
            exit(1);
        }

        exit(0);
    }
}

void filter(int read_fd) {
    // Each process handles one filtering stage
    while (1) {
        int prime;

        // The first number received is the next prime
        int bytes_read = read(read_fd, &prime, sizeof(prime));

        if (bytes_read == 0) {
            // No more numbers to process
            close(read_fd);
            break;
        }

        if (bytes_read != sizeof(prime)) {
            fprintf(2, "primes: cannot receive first number\n");
            close(read_fd);
            exit(1);
        }

        printf("prime %d\n", prime);

        // Create a pipe to forward numbers to the next filter
        int next_pipe[2];

        if (pipe(next_pipe) == -1) {
            fprintf(2, "primes: cannot create next pipe\n");
            close(read_fd);
            exit(1);
        }

        // Fork a child to handle the next filtering stage
        int child = fork();

        if (child == -1) {
            fprintf(2, "primes: cannot create child process\n");

            close(read_fd);
            close(next_pipe[0]);
            close(next_pipe[1]);
            exit(1);

        } else if (child == 0) {
            // Child keeps only the read end of the next pipe
            close(read_fd);
            close(next_pipe[1]);

            // Continue filtering with the new input pipe
            // instead of making a recursive function call
            read_fd = next_pipe[0];
            continue;
        }

        // Parent keeps the old input and new output pipe
        int failed = 0;

        close(next_pipe[0]);

        // Read and filter all remaining numbers
        while (1) {
            int number;
            int bytes_received =
                read(read_fd, &number, sizeof(number));

            if (bytes_received == 0) {
                // All numbers from the previous stage have been read
                break;
            }

            if (bytes_received != sizeof(number)) {
                fprintf(2, "primes: cannot receive number\n");
                failed = 1;
                break;
            }

            // Forward numbers not divisible by this prime
            if (number % prime != 0) {
                int bytes_sent =
                    write(next_pipe[1], &number, sizeof(number));

                if (bytes_sent != sizeof(number)) {
                    fprintf(2, "primes: cannot send filtered number\n");
                    failed = 1;
                    break;
                }
            }
        }

        // Close both pipe ends even if filtering failed
        close(read_fd);
        close(next_pipe[1]);

        // Wait for the next filtering stage even if an error occurred
        int status;
        int child_pid = wait(&status);

        if (child_pid == -1) {
            fprintf(2, "primes: cannot wait for child process\n");
            failed = 1;
        } else if (status != 0) {
            failed = 1;
        }

        if (failed) {
            exit(1);
        }

        // Parent has completed its filtering stage
        break;
    }
}
