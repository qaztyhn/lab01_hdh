#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BUFFER_SIZE 512 // number of bytes per read/write call

int main(int argc, char *argv[]) {
    if (argc != 3) {
        // wrong number of arguments: print usage and exit with an error code
        fprintf(2, "usage: cp src dst\n");
        exit(1);
    }

    int sourceFd = open(argv[1], O_RDONLY);
    if (sourceFd < 0) {
        // source file does not exist or cannot be opened
        fprintf(2, "cp: cannot open %s\n", argv[1]);
        exit(1);
    }

    int destinationFd = open(argv[2], O_WRONLY | O_CREATE | O_TRUNC);
    if (destinationFd < 0) {
        // destination file cannot be created or opened
        fprintf(2, "cp: cannot open %s\n", argv[2]);
        close(sourceFd);
        exit(1);
    }

    char buffer[BUFFER_SIZE]; // temporary storage for the data just read
    int bytesRead; // number of bytes returned by each read call

    while ((bytesRead = read(sourceFd, buffer, sizeof(buffer))) > 0) {
        // write exactly bytesRead bytes
        if (write(destinationFd, buffer, bytesRead) != bytesRead) {
            // fewer bytes were written than requested
            fprintf(2, "cp: write error\n");
            close(sourceFd);
            close(destinationFd);
            exit(1);
        }
    }

    if (bytesRead < 0) {
        // the loop ended because read failed, not because the file ended
        fprintf(2, "cp: read error\n");
        close(sourceFd);
        close(destinationFd);
        exit(1);
    }

    // bytesRead == 0 because the whole file has been read and copied
    close(sourceFd);
    close(destinationFd);
    exit(0);
}