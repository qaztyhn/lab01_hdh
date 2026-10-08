#include "kernel/types.h"
#include "user/user.h"

int main(void) {
    int ping_pipe[2];
    int pong_pipe[2];

    int ping_result = pipe(ping_pipe);
    if (ping_result == -1) {
        fprintf(2, "pingpong: cannot create ping pipe\n");
        exit(1);
    }

    int pong_result = pipe(pong_pipe);
    if (pong_result == -1) {
        fprintf(2, "pingpong: cannot create pong pipe\n");
        exit(1);
    }

    int ping_read_fd = ping_pipe[0];
    int ping_write_fd = ping_pipe[1];

    int pong_read_fd = pong_pipe[0];
    int pong_write_fd = pong_pipe[1];

    int fork_result = fork();

    if (fork_result == -1) {
        fprintf(2, "pingpong: cannot create child process\n");
        exit(1);
    } else if (fork_result == 0) {
        close(ping_write_fd);
        close(pong_read_fd);

        char received_char;

        int bytes_received =
            read(ping_read_fd, &received_char, sizeof(received_char));

        if (bytes_received != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot receive ping\n");
            exit(1);
        }

        int child_pid = getpid();
        printf("%d: received ping\n", child_pid);

        close(ping_read_fd);

        int bytes_sent =
            write(pong_write_fd, &received_char, sizeof(received_char));

        if (bytes_sent != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot send pong\n");
            exit(1);
        }

        close(pong_write_fd);
        exit(0);
    } else {
        close(ping_read_fd);
        close(pong_write_fd);

        char sent_char = 'A';

        int bytes_sent =
            write(ping_write_fd, &sent_char, sizeof(sent_char));

        if (bytes_sent != sizeof(sent_char)) {
            fprintf(2, "pingpong: cannot send ping\n");
            exit(1);
        }

        close(ping_write_fd);

        char received_char;

        int bytes_received =
            read(pong_read_fd, &received_char, sizeof(received_char));

        if (bytes_received != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot receive pong\n");
            exit(1);
        }

        int parent_pid = getpid();
        printf("%d: received pong\n", parent_pid);

        close(pong_read_fd);
        wait(0);
        exit(0);
    }
}