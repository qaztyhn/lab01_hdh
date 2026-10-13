#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"


#define BUFFER_SIZE 512
int main(int argc, char* argv[]) {

    if(argc != 3) {
        fprintf(2, "usage: cp src dst \n");
        exit(1);
    }

    char *src_file_name = argv[1];
    char *dst_file_name = argv[2];

    int isIdentical = strcmp(src_file_name, dst_file_name);
    if(isIdentical == 0){
        fprintf(2, "cp: cannot copy file to itself\n");
        exit(1);
    }

    int src_fd = open(src_file_name, O_RDONLY);
    if(src_fd < 0){
        fprintf(2, "cp: cannot open %s\n", src_file_name);
        exit(1);
    }

    int dst_fd = open(dst_file_name, O_CREATE | O_WRONLY | O_TRUNC);
    if(dst_fd < 0){
        fprintf(2, "cp: cannot open %s\n", dst_file_name);
        close(src_fd);
        exit(1);
    }

    int bytesRead, bytesWrite;
    char buf[BUFFER_SIZE];
    while((bytesRead = read(src_fd, buf, sizeof(buf))) > 0){
        bytesWrite = write(dst_fd, buf, bytesRead);
        if(bytesWrite != bytesRead){
            fprintf(2, "cp: write error\n");
            close(src_fd);
            close(dst_fd);
            exit(1);
        }
    }

    if (bytesRead < 0) {
        fprintf(2, "cp: read error\n");
        close(src_fd);
        close(dst_fd);
        exit(1);
    }

    close(src_fd);
    close(dst_fd);
    exit(0);
}

