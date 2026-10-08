#include "kernel/types.h"
#include "user/user.h"

void filter(int read_fd);

int main(void) {
    int first_pipe[2];

    int pipe_result = pipe(first_pipe);
    if (pipe_result == -1) {
        fprintf(2, "primes: cannot create first pipe\n");
        exit(1);
    }

    int read_fd = first_pipe[0];
    int write_fd = first_pipe[1];

    int fork_result = fork();

    if (fork_result == -1) {
        fprintf(2, "primes: cannot create child process\n");
        exit(1);
    } else if (fork_result == 0) {
        close(write_fd);

        filter(read_fd);
        exit(0);
    } else {
        close(read_fd);

        for (int number = 2; number <= 280; number++) {
            int bytes_sent = write(write_fd, &number, sizeof(number));

            if (bytes_sent != sizeof(number)) {
                fprintf(2, "primes: cannot send number\n");
                exit(1);
            }
        }

        close(write_fd);
        wait(0);
        exit(0);
    }
}

void filter(int read_fd) {
    int prime;
    int prime_bytes_received = read(read_fd, &prime, sizeof(prime));

    if (prime_bytes_received == 0) {
        close(read_fd);
        return;
    }

    if (prime_bytes_received != sizeof(prime)) {
        fprintf(2, "primes: cannot receive first number\n");
        exit(1);
    }

    printf("prime %d\n", prime);

    int next_pipe[2];

    int pipe_result = pipe(next_pipe);
    if (pipe_result == -1) {
        fprintf(2, "primes: cannot create next pipe\n");
        exit(1);
    }

    int next_read_fd = next_pipe[0];
    int next_write_fd = next_pipe[1];

    int fork_result = fork();

    if (fork_result == -1) {
        fprintf(2, "primes: cannot create child process\n");
        exit(1);
    } else if (fork_result == 0) {
        close(next_write_fd);
        close(read_fd);

        filter(next_read_fd);
        exit(0);
    } else {
        close(next_read_fd);

        while (1) {
            int number;
            int bytes_received = read(read_fd, &number, sizeof(number));

            if (bytes_received == 0) {
                break;
            }

            if (bytes_received != sizeof(number)) {
                fprintf(2, "primes: cannot receive number\n");
                exit(1);
            }

            if (number % prime != 0) {
                int bytes_sent =
                    write(next_write_fd, &number, sizeof(number));

                if (bytes_sent != sizeof(number)) {
                    fprintf(2, "primes: cannot send filtered number\n");
                    exit(1);
                }
            }
        }

        close(read_fd);
        close(next_write_fd);
        wait(0);
    }
}