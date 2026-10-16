#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BUFFER_SIZE 512

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(2, "usage: cp src dst\n");
        exit(1);
    }

    char *src_file_name = argv[1];
    char *dst_file_name = argv[2];

    int src_fd = open(src_file_name, O_RDONLY);
    if (src_fd < 0) {
        fprintf(2, "cp: cannot open %s\n", src_file_name);
        exit(1);
    }

    // reject non-regular file (directory, device) as source
    struct stat src_st;
    if (fstat(src_fd, &src_st) < 0) {
        fprintf(2, "cp: cannot stat %s\n", src_file_name);
        close(src_fd);
        exit(1);
    }
    if (src_st.type != T_FILE) {
        fprintf(2, "cp: %s is not a regular file\n", src_file_name);
        close(src_fd);
        exit(1);
    }

    // if dst exists: reject non-regular file, reject copying a file onto itself
    int chk_fd = open(dst_file_name, O_RDONLY);
    if (chk_fd >= 0) {
        struct stat dst_st;
        if (fstat(chk_fd, &dst_st) < 0) {
            fprintf(2, "cp: cannot stat %s\n", dst_file_name);
            close(chk_fd);
            close(src_fd);
            exit(1);
        }
        if (dst_st.type != T_FILE) {
            fprintf(2, "cp: %s is not a regular file\n", dst_file_name);
            close(chk_fd);
            close(src_fd);
            exit(1);
        }
        if (dst_st.dev == src_st.dev && dst_st.ino == src_st.ino) {
            fprintf(2, "cp: cannot copy file to itself\n");
            close(chk_fd);
            close(src_fd);
            exit(1);
        }
        close(chk_fd);
    }

    int dst_fd = open(dst_file_name, O_CREATE | O_WRONLY | O_TRUNC);
    if (dst_fd < 0) {
        fprintf(2, "cp: cannot open %s\n", dst_file_name);
        close(src_fd);
        exit(1);
    }

    int bytes_read, bytes_write;
    char buf[BUFFER_SIZE];
    while ((bytes_read = read(src_fd, buf, sizeof(buf))) > 0) {
        bytes_write = write(dst_fd, buf, bytes_read);
        if (bytes_write != bytes_read) {
            fprintf(2, "cp: write error\n");
            close(src_fd);
            close(dst_fd);
            exit(1);
        }
    }

    if (bytes_read < 0) {
        fprintf(2, "cp: read error\n");
        close(src_fd);
        close(dst_fd);
        exit(1);
    }

    close(src_fd);
    close(dst_fd);
    exit(0);
}