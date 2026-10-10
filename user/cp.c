#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BUFFER_SIZE 512
int main(int argc, char* argv[]) {

    if(argc != 3) {
        printf(2, "usage: cp src dst\n");
        exit(1);
    }

    char *src_file_name = argv[1];
    int is_open_src = open(src_file_name, O_RDONLY);
    if(is_open_src < 0){
        printf(2, "cp: cannot open %s\n", src_file_name);
        exit(1);
    }

    char *dst_file_name = argv[2];
    int is_open_dst = open(dst_file_name, O_CREATE | O_WRONLY | O_TRUNC);
    if(is_open_dst < 0){
        printf(2, "cp: cannot open %s\n", dst_file_name);
        close(is_open_src);
        exit(1);
    }

    int n, w;
    char buf[BUFFER_SIZE];
    while((n = read(is_open_src, buf, sizeof(buf))) > 0){
        w = write(is_open_dst, buf, n);
        if(w != n){
            printf(2, "cp: write error\n");
            close(is_open_src);
            close(is_open_dst);
            exit(1);
        }
    }

    close(is_open_src);
    close(is_open_dst);
    exit(0);
}