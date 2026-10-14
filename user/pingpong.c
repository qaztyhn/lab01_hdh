
#include "kernel/types.h"
#include "user/user.h"

int main(void) {
    // Create two pipes for bidirectional communication
    // ping_pipe: parent -> child
    // pong_pipe: child -> parent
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

    // Fork a child process to communicate with the parent
    int fork_result = fork();

    if (fork_result == -1) {
        fprintf(2, "pingpong: cannot create child process\n");
        exit(1);

    } else if (fork_result == 0) {
        // Child: keep only the ping read end and pong write end
        close(ping_write_fd);
        close(pong_read_fd);

        char received_char;

        // Wait for one byte from the parent through ping_pipe
        int bytes_received = read(ping_read_fd, &received_char, sizeof(received_char));

        if (bytes_received != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot receive ping\n");
            exit(1);
        }

        int child_pid = getpid();
        printf("%d: received ping\n", child_pid);

        // Close the ping pipe after receiving the byte
        close(ping_read_fd);

        // Send the received byte back to the parent
        int bytes_sent = write(pong_write_fd, &received_char, sizeof(received_char));

        if (bytes_sent != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot send pong\n");
            exit(1);
        }

        // Close the pong pipe after sending the response
        close(pong_write_fd);

        exit(0);

    } else {
        // Parent: keep only the ping write end and pong read end
        close(ping_read_fd);
        close(pong_write_fd);

        char sent_char = 'A';

        // Send one byte to the child through ping_pipe
        int bytes_sent = write(ping_write_fd, &sent_char, sizeof(sent_char));

        if (bytes_sent != sizeof(sent_char)) {
            fprintf(2, "pingpong: cannot send ping\n");
            exit(1);
        }

        // Close the ping pipe after sending the byte
        close(ping_write_fd);

        char received_char;

        // Wait for the response from the child through pong_pipe
        int bytes_received = read(pong_read_fd, &received_char, sizeof(received_char));

        if (bytes_received != sizeof(received_char)) {
            fprintf(2, "pingpong: cannot receive pong\n");
            exit(1);
        }

        int parent_pid = getpid();
        printf("%d: received pong\n", parent_pid);

        // Close the remaining pipe
        close(pong_read_fd);

        // Wait for the child and check its exit status
        int status;
        int child_pid = wait(&status);

        if (child_pid == -1) {
            fprintf(2, "pingpong: cannot wait for child process\n");
            exit(1);
        }

        if (status != 0) {
            fprintf(2, "pingpong: child process failed\n");
            exit(1);
        }

        exit(0);
    }
}
