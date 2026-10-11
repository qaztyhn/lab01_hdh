#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define MAX_PATH 512
#define MAX_PREFIX 128 // at most 6 bytes per level, depth is bounded by NOFILE
#define BRANCH_LENGTH 6 // bytes of one indent unit "│   " (3-byte "│" + 3 spaces)
#define NO_DEPTH_LIMIT 0x7fffffff // default depth limit is the largest int

void printUsage(void) {
    fprintf(2, "usage: tree [path] [-L depth] [-d]\n");
    exit(1);
}

// find the next entry of the directory that should be printed
int readNextEntry(int fd, char *path, int isDirOnly, char *name, int *type) {
    struct dirent entry;
    struct stat st;
    int pathLength = strlen(path);

    // entry has entry.inum and entry.name, 2 + 14 = 16 bytes in total
    while (read(fd, &entry, sizeof(entry)) == sizeof(entry)) {
        if (entry.inum == 0) {
            // inum == 0 is an empty slot of a deleted entry, skip it
            continue;
        }

        // inum != 0: not an empty slot, copy the name into the name variable
        memmove(name, entry.name, DIRSIZ);
        name[DIRSIZ] = 0; // add the terminating character
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            // skip the directory itself (.) and its parent (..) to avoid infinite recursion
            continue;
        }

        // build the full path "path/name" to call stat and get the entry type
        path[pathLength] = '/';
        strcpy(path + pathLength + 1, name);
        int statResult = stat(path, &st);
        path[pathLength] = 0; // restore path to its original value

        if (statResult < 0) {
            // stat failed: report it and skip this entry
            fprintf(2, "tree: cannot stat %s\n", name);
            continue;
        }
        if (isDirOnly && st.type != T_DIR) {
            // with -d only directories are printed, skip regular files
            continue;
        }

        *type = st.type; // return the entry type (T_DIR or T_FILE)
        return 1; // found a valid entry
    }

    return 0; // no more entries in the directory
}

// print the whole content of a directory
void printTree(char *path, char *prefix, int level, int maxDepth, int isDirOnly) {
    if (level > maxDepth) {
        // deeper than the -L limit: stop, print nothing more
        return;
    }

    int pathLength = strlen(path);
    int prefixLength = strlen(prefix);

    // check before writing so that the buffers cannot overflow
    if (pathLength + 1 + DIRSIZ >= MAX_PATH || prefixLength + BRANCH_LENGTH >= MAX_PREFIX) {
        fprintf(2, "tree: path too long\n");
        return;
    }

    // open the directory
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(2, "tree: cannot open %s\n", path);
        return;
    }

    char name[DIRSIZ + 1]; // name of the entry being printed
    char nextName[DIRSIZ + 1]; // name of the next entry (read ahead to know if the current one is the last)
    int type = 0; // type of the entry being printed
    int nextType = 0; // type of the next entry

    int hasCurrent = readNextEntry(fd, path, isDirOnly, name, &type);
    while (hasCurrent) {
        int hasNext = readNextEntry(fd, path, isDirOnly, nextName, &nextType);
        int isLast = !hasNext; // if there is a next entry, the current one is not the last

        printf("%s%s%s\n", prefix, isLast ? "└── " : "├── ", name);

        if (type == T_DIR) {
            // the current entry is a directory: go into it to print its content

            // extend path and prefix before the recursive call
            path[pathLength] = '/';
            strcpy(path + pathLength + 1, name);
            strcpy(prefix + prefixLength, isLast ? "    " : "│   ");

            // recursive call
            printTree(path, prefix, level + 1, maxDepth, isDirOnly);

            // restore both so the remaining entries of this directory are printed correctly
            path[pathLength] = 0;
            prefix[prefixLength] = 0;
        }

        // the next entry becomes the current entry of the next iteration
        if (hasNext) {
            strcpy(name, nextName);
            type = nextType;
        }

        hasCurrent = hasNext;
    }

    // close the fd of this directory before returning to the upper level
    close(fd);
}

int main(int argc, char *argv[]) {
    char *rootPath = "."; // default path when none is given
    int maxDepth = NO_DEPTH_LIMIT; // default recursion depth limit
    int isDirOnly = 0; // by default print both files and directories

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            // print directories only
            isDirOnly = 1;
        }
        else if (strcmp(argv[i], "-L") == 0) {
            i++;
            // missing argument, or the argument does not start with a digit
            if (i >= argc || argv[i][0] < '0' || argv[i][0] > '9') {
                printUsage();
            }
            maxDepth = atoi(argv[i]);
        }
        else {
            rootPath = argv[i];
        }
    }

    struct stat st;
    if (stat(rootPath, &st) < 0) {
        fprintf(2, "tree: cannot open %s\n", rootPath);
        exit(1);
    }

    // print the root entry
    printf("%s\n", rootPath);

    if (st.type == T_DIR) {
        // continue only if the root is a directory; for a file just print its name
        char path[MAX_PATH];
        char prefix[MAX_PREFIX];
        if (strlen(rootPath) + 1 + DIRSIZ >= MAX_PATH) {
            fprintf(2, "tree: path too long\n");
            exit(1);
        }
        strcpy(path, rootPath);
        prefix[0] = 0;
        printTree(path, prefix, 1, maxDepth, isDirOnly);
    }

    exit(0);
}