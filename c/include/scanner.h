#ifndef DISKVIEW_SCANNER_H
#define DISKVIEW_SCANNER_H

#include <stdint.h>

int scan_directory(const char *path, uint64_t *total_bytes);

#endif
