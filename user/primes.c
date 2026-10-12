#include "kernel/types.h"
#include "user/user.h"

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
        
        while (1) {
            int prime;

            int bytes_read = read(read_fd, &prime, sizeof(int));
            if (bytes_read == 0) {
                close(read_fd);
                break;
            }

            if (bytes_read != sizeof(prime)) {
                fprintf(2, "primes: cannot receive first number\n");
                exit(1);
            }

            printf("prime %d\n", prime);

            int next_pipe[2];

            if (pipe(next_pipe) == -1) {
                fprintf(2, "primes: cannot create next pipe\n");
                exit(1);
            }

            int child = fork();

            if (child == -1) {
                fprintf(2, "primes: cannot create child process\n");
                exit(1);
            }

            else if (child == 0) {
                close(read_fd);
                close(next_pipe[1]);

                read_fd = next_pipe[0];
                continue;
            }
            
                close(next_pipe[0]);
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
                        int bytes_sent = write(next_pipe[1], &number, sizeof(number));

                        if (bytes_sent != sizeof(number)) {
                            fprintf(2, "primes: cannot send filtered number\n");
                            exit(1);
                        }
                    }
            }

                close(read_fd);
                close(next_pipe[1]);
                wait(0);
                break;
            }
            exit(0);
        }

        
     else {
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

