#include "kernel/types.h"
#include "user/user.h"

int main(void) {

    int ping_pipe[2]; // parent -> child
    int pong_pipe[2]; // child -> parent

    if (pipe(ping_pipe) == -1) {
        fprintf(2, "pingpong: cannot create ping pipe\n");
        exit(1);
    }

    if (pipe(pong_pipe) == -1) {
        fprintf(2, "pingpong: cannot create pong pipe\n");
        close(ping_pipe[0]);
        close(ping_pipe[1]);
        exit(1);
    }

    int fork_result = fork();

    if (fork_result == -1) {
        fprintf(2, "pingpong: cannot create child process\n");
        close(ping_pipe[0]);
        close(ping_pipe[1]);
        close(pong_pipe[0]);
        close(pong_pipe[1]);
        exit(1);
    }

    if (fork_result == 0) {
        // Child keeps only the ping read end and pong write end.
        close(ping_pipe[1]);
        close(pong_pipe[0]);

        char received_char;
        int bytes_received =
            read(ping_pipe[0], &received_char, sizeof(received_char));

        close(ping_pipe[0]);

        if (bytes_received != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot receive ping\n");
            close(pong_pipe[1]);
            exit(1);
        }

        printf("%d: received ping\n", getpid());

        int bytes_sent =
            write(pong_pipe[1], &received_char, sizeof(received_char));

        close(pong_pipe[1]);

        if (bytes_sent != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot send pong\n");
            exit(1);
        }

        exit(0);
    }

    // Parent keeps only the ping write end and pong read end.
    close(ping_pipe[0]);
    close(pong_pipe[1]);

    int failed = 0;
    char sent_char = 'A';

    int bytes_sent = write(ping_pipe[1], &sent_char, sizeof(sent_char));

    // Close even if writing failed, so the child can receive EOF.
    close(ping_pipe[1]);

    if (bytes_sent != sizeof(sent_char)) {
        fprintf(2, "pingpong: cannot send ping\n");
        failed = 1;
    }

    if (!failed) {
        char received_char;
        int bytes_received = read(pong_pipe[0], &received_char, sizeof(received_char));

        if (bytes_received != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot receive pong\n");
            failed = 1;
        } else {
            printf("%d: received pong\n", getpid());
        }
    }

    close(pong_pipe[0]);

    // Wait for the child even if sending or receiving failed.
    int status;
    int child_pid = wait(&status);

    if (child_pid == -1) {
        fprintf(2, "pingpong: cannot wait for child process\n");
        failed = 1;
    } else if (status != 0) {
        fprintf(2, "pingpong: child process failed\n");
        failed = 1;
    }

    exit(failed);
}