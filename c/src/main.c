#include "scanner.h"

#include <inttypes.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
    const char *path = argc > 1 ? argv[1] : ".";
    uint64_t total_bytes = 0;

    int status = scan_directory(path, &total_bytes);

    printf("\nTotal: %.2f MiB\n",
           (double)total_bytes / (1024.0 * 1024.0));

    if (status != 0) {
        fprintf(stderr, "Scan incomplete.\n");
        return 1;
    }

    return 0;
}
