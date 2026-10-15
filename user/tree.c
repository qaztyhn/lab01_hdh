#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"
#include "user/user.h"

#define MAX_LEVEL (MAXPATH / 2) // a level needs at least 2 chars ("/x") in a path
#define NO_DEPTH_LIMIT 0x7fffffff // default depth limit is the largest int

// one printable entry of a directory, kept in memory so the fd can be closed early
struct item {
    char name[DIRSIZ + 1];
    int type;
};

void printUsage(void);
int readFull(int fd, void *buf, int size);
int readNextEntry(int fd, char *path, int isDirOnly, char *name, int *type, int *failed);
int printTree(char *path, char *isLast, int level, int maxDepth, int isDirOnly);
int parseDepth(char *s);

int main(int argc, char *argv[]) {
    char *rootPath = "."; // default path when none is given
    int maxDepth = NO_DEPTH_LIMIT; // default recursion depth limit
    int isDirOnly = 0; // by default print both files and directories
    int pathGiven = 0; // set when a path argument has been seen

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            // print directories only
            isDirOnly = 1;
        }
        else if (strcmp(argv[i], "-L") == 0) {
            i++;
            if (i >= argc) {
                // missing argument after -L
                printUsage();
            }

            maxDepth = parseDepth(argv[i]);
            if (maxDepth < 0) {
                // the argument is not a valid non-negative number
                printUsage();
            }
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

    // the root path must fit in the path buffer
    if (strlen(rootPath) >= MAXPATH) {
        fprintf(2, "tree: path too long\n");
        exit(1);
    }
    
    struct stat st;
    if (stat(rootPath, &st) < 0) {
        fprintf(2, "tree: cannot open %s\n", rootPath);
        exit(1);
    }

    // print the root entry
    printf("%s\n", rootPath);

    int status = 0;
    if (st.type == T_DIR) {
        // continue only if the root is a directory; for a file just print its name
        char path[MAXPATH];
        // isLast[j] is 1 if the ancestor at level j + 1 is the last entry
        char isLast[MAX_LEVEL];
        strcpy(path, rootPath);
        status = printTree(path, isLast, 1, maxDepth, isDirOnly);
    }

    exit(status);
}

void printUsage(void) {
    fprintf(2, "usage: tree [path] [-L depth] [-d]\n");
    exit(1);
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

// find the next entry of the directory that should be printed
int readNextEntry(int fd, char *path, int isDirOnly, char *name, int *type, int *failed) {
    struct dirent entry;
    struct stat st;
    int pathLength = strlen(path);

    // entry has entry.inum and entry.name, 2 + 14 = 16 bytes in total
    int n;
    while ((n = readFull(fd, &entry, sizeof(entry))) == sizeof(entry)) {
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

        // check path length per entry
        if (pathLength + 1 + strlen(name) >= MAXPATH) {
            fprintf(2, "tree: path too long: %s/%s\n", path, name);
            *failed = 1;
            continue;
        }

        // build the full path "path/name" to call stat and get the entry type
        path[pathLength] = '/';
        strcpy(path + pathLength + 1, name);
        int statResult = stat(path, &st);
        if (statResult < 0) {
            fprintf(2, "tree: cannot stat %s\n", path);
        }
        path[pathLength] = 0; // restore path to its original value

        if (statResult < 0) {
            *failed = 1;
            continue;
        }
        if (isDirOnly && st.type != T_DIR) {
            // with -d only directories are printed, skip regular files
            continue;
        }

        *type = st.type; // return the entry type (T_DIR or T_FILE)
        return 1; // found a valid entry
    }
    if (n != 0) {
        // n == 0: EOF
        // n < 0: read failed
        // 0 < n < sizeof(entry): EOF in the middle of an entry
        fprintf(2, "tree: cannot read %s\n", path);
        *failed = 1;
    }
    return 0; // no more entries in the directory
}

// print the whole content of a directory
// return 1 if any error happened, 0 otherwise
int printTree(char *path, char *isLast, int level, int maxDepth, int isDirOnly) {
    if (level > maxDepth) {
        // only reachable with -L 0: print the root only
        return 0;
    }

    int pathLength = strlen(path);

    // open the directory
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(2, "tree: cannot open %s\n", path);
        return 1;
    }

    // the directory size gives an upper bound of the number of entries
    struct stat dirStat;
    if (fstat(fd, &dirStat) < 0) {
        fprintf(2, "tree: cannot stat %s\n", path);
        close(fd);
        return 1;
    }
    int maxEntries = dirStat.size / sizeof(struct dirent);

    // the entries are kept in memory (freed only after the subtree is printed)
    // so that the fd can be closed before recursing
    // allocate at least one slot so that malloc is never called with 0
    struct item *items = malloc((maxEntries > 0 ? maxEntries : 1) * sizeof(struct item));
    if (items == 0) {
        fprintf(2, "tree: out of memory\n");
        close(fd);
        return 1;
    }

    // read all printable entries into memory
    int failed = 0; // becomes 1 if reading this directory or any subdirectory fails
    int count = 0;
    while (count < maxEntries && readNextEntry(fd, path, isDirOnly, items[count].name, &items[count].type, &failed)) {
        count++;
    }

    // close the fd before recursing, so only one fd is open at any time
    close(fd);

    for (int i = 0; i < count; i++) {
        int isLastEntry = (i == count - 1); // the last entry of the array is the last one printed
        
        // print the branch of every ancestor
        for (int j = 0; j < level - 1; j++) {
            printf("%s", isLast[j] ? "    " : "│   ");
        }
        printf("%s%s\n", isLastEntry ? "└── " : "├── ", items[i].name);

        if (items[i].type == T_DIR && level < maxDepth) {
            // isLast[level - 1] must be a valid index
            if (level > MAX_LEVEL) {
                fprintf(2, "tree: too deep to list %s\n", items[i].name);
                failed = 1;
                continue;
            }

            // record this entry before recursing, so the children can draw their branches
            isLast[level - 1] = isLastEntry;

            // extend path before the recursive call
            path[pathLength] = '/';
            strcpy(path + pathLength + 1, items[i].name);

            // recursive call
            if (printTree(path, isLast, level + 1, maxDepth, isDirOnly)) {
                failed = 1;
            }

            // restore so the remaining entries of this directory are printed correctly
            path[pathLength] = 0;
        }
    }

    free(items);
    return failed;
}

// parse a non-negative decimal number
// return -1 if the whole string is not a valid number
int parseDepth(char *s) {
    if (*s == 0) {
        // an empty string is not a number
        return -1;
    }

    int value = 0;
    int overflow = 0;
    for (; *s; s++) {
        if (*s < '0' || *s > '9') {
            // any non-digit character makes the whole string invalid
            return -1;
        }
        int digit = *s - '0';
        if (value > (NO_DEPTH_LIMIT - digit) / 10) {
            // value * 10 + digit > NO_DEPTH_LIMIT
            overflow = 1;
        }
        else {
            value = value * 10 + digit;
        }
    }

    // a number too large to store is treated as NO_DEPTH_LIMIT
    return overflow ? NO_DEPTH_LIMIT : value;
}