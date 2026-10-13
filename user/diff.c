#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define MAX_LINE 512

// Thêm tham số truncated để báo dòng bị cắt
// read one line from fd into buf, without the trailing '\n'
// return: số ký tự đã lưu (>= 0), -1 nếu EOF, -2 nếu lỗi read
// *truncated = 1 nếu dòng dài hơn max - 1 ký tự
int readLine(int fd, char *buf, int max, int *truncated) {
    char c;
    int i = 0;
    int got = 0;
    int n;

    *truncated = 0;

    // Lưu kết quả read vào n để phân biệt EOF (0) và lỗi (<0)
    while ((n = read(fd, &c, 1)) == 1) {
        got = 1;
        if (c == '\n') {
            break;
        }
        if (i < max - 1) {
            buf[i++] = c;
        } else {
            *truncated = 1; // phần còn lại của dòng bị bỏ -> phải báo
        }
    }

    buf[i] = 0; // null-terminate the line

    if (n < 0) {
        return -2; // lỗi đọc file
    }
    if (!got) {
        return -1; // EOF: nothing was read
    }
    return i;
}

int main(int argc, char *argv[]) {
    char *file[2];
    int nfile = 0, isQuiet = 0, differ = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-q") == 0) {
            isQuiet = 1;
        }
        else {
            if (nfile < 2) {
                file[nfile] = argv[i];
            }
            nfile++; // keep counting to detect extra arguments
        }
    }

    // exit codes:
    // 0 = files are identical
    // 1 = files differ
    // 2 = error
    if (nfile != 2) {
        fprintf(2, "usage: diff [-q] file1 file2\n");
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

    char line1[MAX_LINE], line2[MAX_LINE];
    int nline1, nline2;
    int trunc1, trunc2;
    for (int line = 1; ; line++) {
        nline1 = readLine(fd1, line1, MAX_LINE, &trunc1);
        nline2 = readLine(fd2, line2, MAX_LINE, &trunc2);

        if (nline1 == -2 || nline2 == -2) {
            fprintf(2, "diff: read error at line %d\n", line);
            close(fd1);
            close(fd2);
            exit(2);
        }

        // Dòng quá dài -> báo lỗi, không so sánh sai
        if (trunc1 || trunc2) {
            fprintf(2, "diff: line %d too long (max %d chars)\n",
                    line, MAX_LINE - 1);
            close(fd1);
            close(fd2);
            exit(2);
        }

        if (nline1 < 0 && nline2 < 0) {
            // both files ended
            break;
        }
        if (nline1 >= 0 && nline2 >= 0 && strcmp(line1, line2) == 0) {
            // identical lines
            continue;
        }
        differ = 1;
        if (isQuiet) {
            // -q: stop at the first difference
            printf("diff: files differ\n");
            break;
        }

        // a file that has already ended is shown as EOF
        printf("%s:%d: < %s\n", file[0], line, nline1 < 0 ? "EOF" : line1);
        printf("%s:%d: > %s\n", file[1], line, nline2 < 0 ? "EOF" : line2);
    }

    close(fd1);
    close(fd2);
    exit(differ);
}