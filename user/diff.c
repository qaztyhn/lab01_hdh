#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

#define MAX_LINE 512        

int readline(int fd, char *buf, int max){
    int i = 0;
    char c;
    int n = 0;
    while(i < max -1){
        n = read(fd, &c, 1);
        if(n <= 0){
            break;
        }
        if(c == '\n'){
            break;
        }
        if(c == '\r'){
            continue;
        }
        buf[i] = c;
        i++;
    }
    if(n <= 0 && i == 0){
        return -1;
    }
    buf[i] = '\0';
    return i;
}


int main(int argc, char *argv[]) {
    char *file1 = 0;
    char *file2 = 0;
    int quite = 0;

    if(argc < 3 || argc > 4){
        fprintf(2, "Usage: diff [-q] file1 file2\n");
        exit(1);
    }

    if(argc == 3){
        file1 = argv[1];
        file2 = argv[2];
    }
    if(argc == 4){
        if(strcmp(argv[1], "-q") == 0){
            quite = 1;
            file1 = argv[2];
            file2 = argv[3];
        } else {
            fprintf(2, "Usage: diff [-q] file1 file2\n");
            exit(1);
        }
    }

    int fd1 = open(file1, O_RDONLY);
    int fd2 = open(file2, O_RDONLY);

    if(fd1 < 0){
        fprintf(2, "diff: cannot open %s\n", file1);
        exit(1);
    }
    if(fd2 < 0){
        fprintf(2, "diff: cannot open %s\n", file2);
        exit(1);
    }

    char line1[MAX_LINE];
    char line2[MAX_LINE];
    int find_diff = 0;
    int line_num = 1;

    while(1){
        int r1 = readline(fd1, line1, sizeof(line1));
        int r2 = readline(fd2, line2, sizeof(line2));

        if (r1 < 0 && r2 < 0){
            break;
        }

        if(r1 < 0){
            if(quite == 1){
                fprintf(2, "diff: files differ\n");
                close(fd1);
                close(fd2);
                exit(1);
            }
            fprintf(1, "%s:%d: < %s\n", file1, line_num, "EOF");
            fprintf(1, "%s:%d: > %s\n", file2, line_num, line2);
        }
        else if (r2 < 0){
            if(quite == 1){
                fprintf(2, "diff: files differ\n");
                close(fd1);
                close(fd2);
                exit(1);
            }
            fprintf(1, "%s:%d: < %s\n", file1, line_num, line1);
            fprintf(1, "%s:%d: > %s\n", file2, line_num, "EOF");
        }
        else {
            if(strcmp(line1, line2) != 0){
                find_diff = 1;
                if(quite == 1){
                    fprintf(2, "diff: files differ\n");
                    close(fd1);
                    close(fd2);
                    exit(1);
                }
                fprintf(1, "%s:%d: < %s\n", file1, line_num, line1);
                fprintf(1, "%s:%d: > %s\n", file2, line_num, line2);
            }
        }
        line_num++;
    }

    close(fd1);
    close(fd2); 
    exit(find_diff ? 1 : 0);
}