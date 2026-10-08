#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

#define MAX_LINE 512        

int readline(int fd, char *buf, int max){
    int i = 0;
    char c;
    int n;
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
    if(n < 0 && i == 0){
        return -1;
    }
    buf[i] = '\0';
    return i;
}


int main(int argc, char *argv[]) {
    char *file1 = 0;
    char *file2 = 0;
    int quite = 0;

    if(argc < 4 || argc > 5){
        fprintf(2, "Usage: diff [-q] file1 file2\n");
        exit(1);
    }

    if(argc == 4){
        file1 = argv[1];
        file2 = argv[2];
    }
    if(argc == 5){
        if(strcmp(argv[2], "-q") == 0){
            quite = 1;
            file1 = argv[3];
            file2 = argv[4];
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
    int line_num = 1;
    while(1){
        int r1 = readline(fd1, line1, sizeof(line1));
        int r2 = readline(fd2, line2, sizeof(line2));

        if(r1 < 0){
            if(quite == 1){
                fprintf(2, "diff: files differ");
                close(fd1);
                close(fd2);
                exit(0);
            }
            fprintf(2, "%s:%d: < %s\n", file1, line_num, "EOF");
            fprintf(2, "%s:%d: > %s\n", file2, line_num, line2);
        }
        else if (r2 < 0){
            if(quite == 1){
                fprintf(2, "diff: files differ");
                close(fd1);
                close(fd2);
                exit(0);
            }
            fprintf(2, "%s:%d: < %s\n", file1, line_num, line1);
            fprintf(2, "%s:%d: > %s\n", file2, line_num, "EOF");
        }
        else {
            if(strcmp(line1, line2) != 0){
                if(quite == 1){
                    fprintf(2, "diff: files differ");
                    close(fd1);
                    close(fd2);
                    exit(0);
                }
                fprintf(2, "%s:%d: < %s\n", file1, line_num, line1);
                fprintf(2, "%s:%d: > %s\n", file2, line_num, line2);
            }
        }
        line_num++;
    }

    close(fd1);
    close(fd2); 
    exit(0);

}