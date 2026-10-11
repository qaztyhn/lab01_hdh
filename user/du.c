#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define MAX_PATH 512

void printUsage(void) {
    fprintf(2, "usage: du [path] [-a] [-s]\n");
    exit(1);
}

void printSize(long size, char *path) {
    printf("%d\t%s\n", (int)size, path);
}

// return the total size in bytes of path (a file or a whole directory tree)
long calculateSize(char *path, int isShowAll, int isPrinting) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(2, "du: cannot open %s\n", path);
        return 0;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        fprintf(2, "du: cannot stat %s\n", path);
        close(fd);
        return 0;
    }

    if (st.type != T_DIR) {
        // a file or a device: its size is simply st.size
        close(fd);
        if (isPrinting && isShowAll) {
            printSize((long)st.size, path);
        }
        return (long)st.size;
    }

    // check before writing so that the buffers cannot overflow
    int pathLength = strlen(path);
    if (pathLength + 1 + DIRSIZ >= MAX_PATH) {
        fprintf(2, "du: path too long\n");
        close(fd);
        return 0;
    }

    long totalSize = 0;
    struct dirent entry;
    char name[DIRSIZ + 1];

    // entry has entry.inum and entry.name, 2 + 14 = 16 bytes in total
    while (read(fd, &entry, sizeof(entry)) == sizeof(entry)) {
        if (entry.inum == 0) {
            // inum == 0 is an empty slot of a deleted entry, skip it
            continue;
        }

        // inum != 0: not an empty slot, copy the name into the name variable
        memmove(name, entry.name, DIRSIZ);
        name[DIRSIZ] = 0;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            // skip the directory itself (.) and its parent (..) to avoid infinite recursion
            continue;
        }

        // extend path with "/name", recurse, then restore path
        path[pathLength] = '/';
        strcpy(path + pathLength + 1, name);
        totalSize += calculateSize(path, isShowAll, isPrinting);
        path[pathLength] = 0;
    }

    close(fd);

    // print the directory after its children, so the total is already known
    if (isPrinting) {
        printSize(totalSize, path);
    }

    return totalSize;
}

int main(int argc, char *argv[]) {
    char *rootPath = "."; // default path when none is given
    int isShowAll = 0; // by default print directories only
    int isSummary = 0; // by default print one line per directory

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-a") == 0) {
            isShowAll = 1; // print files as well as directories
        }
        else if (strcmp(argv[i], "-s") == 0) {
            isSummary = 1; // print only the total size of path
        }
        else if (argv[i][0] == '-') {
            printUsage(); // unknown option
        }
        else {
            rootPath = argv[i];
        }
    }

    struct stat st;
    if (stat(rootPath, &st) < 0) {
        fprintf(2, "du: cannot open %s\n", rootPath);
        exit(1);
    }

    if (st.type != T_DIR) {
        isShowAll = 1; // a file given as argument is always reported
    }

    if (strlen(rootPath) + 1 + DIRSIZ >= MAX_PATH) {
        fprintf(2, "du: path too long\n");
        exit(1);
    }

    // work on a private copy because calculateSize modifies the buffer
    char path[MAX_PATH];
    strcpy(path, rootPath);

    // with -s nothing is printed while walking, only the final total
    long totalSize = calculateSize(path, isShowAll, !isSummary);
    if (isSummary) {
        printSize(totalSize, path);
    }

    exit(0);
}