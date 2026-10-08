#include "kernel/types.h"
#include "user/user.h"


int main(void) {
    int ping_pipe[2];
    int pong_pipe[2];

    int ping_result = pipe(ping_pipe);
    int pong_result = pipe(pong_pipe);

    if (ping_result == -1 || pong_result == -1) {
        exit(1);
    }

    
    int ping_read = ping_pipe[0];
    int ping_write = ping_pipe[1];

    int pong_read = pong_pipe[0];
    int pong_write = pong_pipe[1];



    int child = fork();

    if (child == -1) {
        exit(1);
    }

    else if (child == 0) {
        close(ping_write);
        close(pong_read);

        char received;

        int bytes_received = read(ping_read, &received, 1);
        int child_pid = getpid();

        if (bytes_received == 1) {
            printf("%d: received ping\n", child_pid);
        }
        else {
            exit(1);
        }

        int bytes_sent = write(pong_write, &received, 1);

        if (bytes_sent != 1) {
            exit(1);
        }

        close(ping_read);
        close(pong_write);
        exit(0);
    }

    else {

        close(ping_read);
        close(pong_write);

        char send  = 'A';

        int bytes_sent = write(ping_write, &send, 1);

        int parent_pid = getpid();

        if (bytes_sent != 1) {
            exit(1);
        }

        char received; 

        int bytes_received = read(pong_read, &received, 1);

        if (bytes_received == 1) {
            printf("%d: received pong\n", parent_pid);
        }
        else {
            exit(1);
        }

        wait(0);
        close(ping_write);
        close(pong_read);
        exit(0);

    }
}