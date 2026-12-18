#define _POSIX_C_SOURCE 200809L

#include "scanner.h"

#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int scan_directory(const char *path, uint64_t *total_bytes) {
    DIR *directory = opendir(path);

    if (directory == NULL) {
        perror(path);
        return -1;
    }

    int status = 0;

    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(directory);

        if (entry == NULL) {
            if (errno != 0) {
                perror("readdir");
                status = -1;
            }
            break;
        }

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        size_t length = strlen(path) + strlen(entry->d_name) + 2;
        char *full_path = malloc(length);

        if (full_path == NULL) {
            perror("malloc");
            status = -1;
            break;
        }

        snprintf(full_path, length, "%s/%s", path, entry->d_name);

        struct stat info;

        if (lstat(full_path, &info) != 0) {
            perror(full_path);
            status = -1;
        } else if (S_ISDIR(info.st_mode)) {
            if (scan_directory(full_path, total_bytes) != 0) {
                status = -1;
            }
        } else if (S_ISREG(info.st_mode)) {
            uint64_t size = (uint64_t)info.st_size;

            if (UINT64_MAX - *total_bytes < size) {
                fprintf(stderr, "Size overflow: %s\n", full_path);
                status = -1;
            } else {
                *total_bytes += size;
                printf("%" PRIu64 " B  %s\n", size, full_path);
            }
        }

        free(full_path);
    }

    if (closedir(directory) != 0) {
        perror("closedir");
        status = -1;
    }

    return status;
}
