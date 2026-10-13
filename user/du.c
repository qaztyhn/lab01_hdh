#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"
#include "user/user.h"

void printUsage(void);
void printSize(long size, char *path);
int readFull(int fd, void *buf, int size);
long calculateSize(char *path, int isShowAll, int isPrinting, int *failed);

int main(int argc, char *argv[]) {
    char *rootPath = "."; // default path when none is given
    int isShowAll = 0; // by default print directories only
    int isSummary = 0; // by default print one line per directory
    int pathGiven = 0; // set when a path argument has been seen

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
            // a path argument: only one is allowed
            if (pathGiven) {
                printUsage();
            }
            rootPath = argv[i];
            pathGiven = 1;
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

    if (st.type == T_DIR && strlen(rootPath) + 1 + DIRSIZ >= MAXPATH) {
        fprintf(2, "du: path too long\n");
        exit(1);
    }

    // work on a private copy because calculateSize modifies the buffer
    char path[MAXPATH];
    strcpy(path, rootPath);

    // with -s nothing is printed while walking, only the final total
    int failed = 0;
    long totalSize = calculateSize(path, isShowAll, !isSummary, &failed);
    if (isSummary) {
        printSize(totalSize, path);
    }

    exit(failed);
}

void printUsage(void) {
    fprintf(2, "usage: du [path] [-a] [-s]\n");
    exit(1);
}

void printSize(long size, char *path) {
    printf("%d\t%s\n", (int)size, path);
}

// read until size bytes are read or EOF is reached
int readFull(int fd, void *buf, int size) {
    int total = 0;
    while (total < size) {
        int n = read(fd, (char *)buf + total, size - total);
        if (n < 0) {
            return -1;
        }
        if (n == 0) {
            // EOF
            break;
        }
        total += n;
    }
    return total;
}

// return the total size in bytes of path (a file or a whole directory tree)
long calculateSize(char *path, int isShowAll, int isPrinting, int *failed) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(2, "du: cannot open %s\n", path);
        *failed = 1;
        return 0;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        fprintf(2, "du: cannot stat %s\n", path);
        close(fd);
        *failed = 1;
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
    if (pathLength + 1 + DIRSIZ >= MAXPATH) {
        fprintf(2, "du: path too long\n");
        close(fd);
        *failed = 1;
        return 0;
    }

    // read the whole directory into memory, then close the fd before recursing
    int count = st.size / sizeof(struct dirent);
    struct dirent *entries = malloc((count > 0 ? count : 1) * sizeof(struct dirent));
    if (entries == 0) {
        fprintf(2, "du: out of memory\n");
        close(fd);
        *failed = 1;
        return 0;
    }
    int n = readFull(fd, entries, count * sizeof(struct dirent));
    close(fd);
    if (n != (int)(count * sizeof(struct dirent))) {
        // n < 0: read failed
        // 0 <= n < expected: EOF came earlier than the directory size says
        fprintf(2, "du: cannot read %s\n", path);
        *failed = 1;
        count = n > 0 ? n / sizeof(struct dirent) : 0; // use what was read
    }

    long totalSize = 0;
    char name[DIRSIZ + 1];
    for (int i = 0; i < count; i++) {
        if (entries[i].inum == 0) {
            // inum == 0 is an empty slot of a deleted entry, skip it
            continue;
        }

        // inum != 0: not an empty slot, copy the name into the name variable
        memmove(name, entries[i].name, DIRSIZ);
        name[DIRSIZ] = 0;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            // skip the directory itself (.) and its parent (..) to avoid infinite recursion
            continue;
        }

        // extend path with "/name", recurse, then restore path
        path[pathLength] = '/';
        strcpy(path + pathLength + 1, name);
        totalSize += calculateSize(path, isShowAll, isPrinting, failed);
        path[pathLength] = 0;
    }
    free(entries);

    // print the directory after its children, so the total is already known
    if (isPrinting) {
        printSize(totalSize, path);
    }

    return totalSize;
}