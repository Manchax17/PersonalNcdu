#ifndef DISKVIEW_SCANNER_H
#define DISKVIEW_SCANNER_H

#include <stdint.h>

int scan_directory(const char *path, uint64_t *total_bytes);
typedef struct {
    char *path;
    uint64_t size_bytes;
    int is_directory;
} ScanEntry;

typedef struct {
    ScanEntry *entries;
    size_t count;
    size_t capacity;
} ScanResult;


#endif
