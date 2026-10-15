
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
    while (1) {
        int prime;
        int n = read(read_fd, &prime, sizeof(prime));

        if (n == 0) {
            close(read_fd);
            return;
        }

        if (n != sizeof(prime)) {
            fprintf(2, "primes: cannot receive first number\n");
            close(read_fd);
            exit(1);
        }

        printf("prime %d\n", prime);

        // Find the first number that needs forwarding.
        int number;

        while (1) {
            n = read(read_fd, &number, sizeof(number));

            if (n == 0) {
                // Nothing to forward: no child is needed.
                close(read_fd);
                return;
            }

            if (n != sizeof(number)) {
                fprintf(2, "primes: cannot receive number\n");
                close(read_fd);
                exit(1);
            }

            if (number % prime != 0) {
                break;
            }
        }

        // There is a number to forward, so create the next stage.
        int next_pipe[2];

        if (pipe(next_pipe) == -1) {
            fprintf(2, "primes: cannot create next pipe\n");
            close(read_fd);
            exit(1);
        }

        int child = fork();

        if (child == -1) {
            fprintf(2, "primes: cannot create child process\n");
            close(read_fd);
            close(next_pipe[0]);
            close(next_pipe[1]);
            exit(1);
        }

        if (child == 0) {
            close(read_fd);
            close(next_pipe[1]);

            read_fd = next_pipe[0];

            // Continue the OUTER loop to read the child's prime.
            continue;
        }

        close(next_pipe[0]);

        int failed = 0;

        // Forward the first number already found above.
        if (write(next_pipe[1], &number, sizeof(number))
                != sizeof(number)) {
            fprintf(2, "primes: cannot send filtered number\n");
            failed = 1;
        }

        // Filter and forward the remaining numbers to the SAME child.
        while (!failed) {
            n = read(read_fd, &number, sizeof(number));

            if (n == 0) {
                break;
            }

            if (n != sizeof(number)) {
                fprintf(2, "primes: cannot receive number\n");
                failed = 1;
                break;
            }

            if (number % prime != 0) {
                if (write(next_pipe[1], &number, sizeof(number))
                        != sizeof(number)) {
                    fprintf(2, "primes: cannot send filtered number\n");
                    failed = 1;
                    break;
                }
            }
        }

        close(read_fd);
        close(next_pipe[1]);

        int status;
        if (wait(&status) == -1) {
            fprintf(2, "primes: cannot wait for child process\n");
            failed = 1;
        } else if (status != 0) {
            failed = 1;
        }

        if (failed) {
            exit(1);
        }

        return;
    }
}