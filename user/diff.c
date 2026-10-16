#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define MAX_LINE 512

// read one line from fd into buf, without the trailing '\n'
// return: number of stored characters (>= 0), -1 on EOF, -2 on read error
// *truncated is set to 1 if the line is longer than max - 1 characters
int read_line(int fd, char *buf, int max, int *truncated) {
    char c;
    int i = 0;
    int got = 0;
    int n;

    *truncated = 0;

    // keep read()'s result in n to tell EOF (0) apart from an error (< 0)
    while ((n = read(fd, &c, 1)) == 1) {
        got = 1;
        if (c == '\n') {
            break;
        }
        if (i < max - 1) {
            buf[i++] = c;
        } else {
            *truncated = 1; // the rest of the line is dropped, so report it
        }
    }

    buf[i] = 0; // null-terminate the line

    if (n < 0) {
        return -2; // read error
    }
    if (!got) {
        return -1; // EOF: nothing was read
    }
    return i;
}

int main(int argc, char *argv[]) {
    char *file[2];
    int n_file = 0, is_quiet = 0, differ = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-q") == 0) {
            is_quiet = 1;
        }
        else {
            if (n_file < 2) {
                file[n_file] = argv[i];
            }
            n_file++; // keep counting to detect extra arguments
        }
    }

    // exit codes:
    // 0 = files are identical
    // 1 = files differ
    // 2 = error
    if (n_file != 2) {
        fprintf(2, "usage: diff file1 file2 [-q]\n");
        exit(2);
    }

    int fd1, fd2;
    if ((fd1 = open(file[0], O_RDONLY)) < 0) {
        fprintf(2, "diff: cannot open %s\n", file[0]);
        exit(2);
    }
    if ((fd2 = open(file[1], O_RDONLY)) < 0) {
        fprintf(2, "diff: cannot open %s\n", file[1]);
        close(fd1);
        exit(2);
    }

    // reject non-regular files
    struct stat st1, st2;
    if (fstat(fd1, &st1) < 0) {
        fprintf(2, "diff: cannot stat %s\n", file[0]);
        close(fd1);
        close(fd2);
        exit(2);
    }
    if (st1.type != T_FILE) {
        fprintf(2, "diff: %s is not a regular file\n", file[0]);
        close(fd1);
        close(fd2);
        exit(2);
    }

    if (fstat(fd2, &st2) < 0) {
        fprintf(2, "diff: cannot stat %s\n", file[1]);
        close(fd1);
        close(fd2);
        exit(2);
    }
    if (st2.type != T_FILE) {
        fprintf(2, "diff: %s is not a regular file\n", file[1]);
        close(fd1);
        close(fd2);
        exit(2);
    }

    char line1[MAX_LINE], line2[MAX_LINE];
    int n_line1, n_line2;
    int trunc1, trunc2;
    for (int line = 1; ; line++) {
        n_line1 = read_line(fd1, line1, MAX_LINE, &trunc1);
        n_line2 = read_line(fd2, line2, MAX_LINE, &trunc2);

        if (n_line1 == -2) {
            fprintf(2, "diff: %s: read error at line %d\n", file[0], line);
            close(fd1);
            close(fd2);
            exit(2);
        }
        if (n_line2 == -2) {
            fprintf(2, "diff: %s: read error at line %d\n", file[1], line);
            close(fd1);
            close(fd2);
            exit(2);
        }

        // line too long -> report an error instead of comparing wrongly
        if (trunc1) {
            fprintf(2, "diff: %s: line %d too long (max %d chars)\n", file[0],
                    line, MAX_LINE - 1);
            close(fd1);
            close(fd2);
            exit(2);
        }
        if (trunc2) {
            fprintf(2, "diff: %s: line %d too long (max %d chars)\n", file[1],
                    line, MAX_LINE - 1);
            close(fd1);
            close(fd2);
            exit(2);
        }

        if (n_line1 < 0 && n_line2 < 0) {
            // both files ended
            break;
        }
        if (n_line1 >= 0 && n_line1 == n_line2 && memcmp(line1, line2, n_line1) == 0) {
            // identical lines
            continue;
        }
        differ = 1;
        if (is_quiet) {
            // -q: stop at the first difference
            printf("diff: files differ\n");
            break;
        }

        // a file that has already ended is shown as EOF
        printf("%s:%d: < %s\n", file[0], line, n_line1 < 0 ? "EOF" : line1);
        printf("%s:%d: > %s\n", file[1], line, n_line2 < 0 ? "EOF" : line2);
    }

    close(fd1);
    close(fd2);
    exit(differ);
}