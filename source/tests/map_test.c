#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <hex-address> <length>\n", argv[0]);
        return 1;
    }

    unsigned long addr = strtoul(argv[1], NULL, 0);
    size_t length = (size_t)strtoul(argv[2], NULL, 0);

    long page = sysconf(_SC_PAGE_SIZE);
    if (page <= 0) page = 4096;
    unsigned long aligned = addr & ~(page - 1);
    unsigned long delta = addr - aligned;
    size_t maplen = length + delta;

    printf("Attempting to map addr=0x%lX length=%zu -> aligned=0x%lX delta=%lu maplen=%zu page=%ld\n",
           addr, length, aligned, delta, maplen, page);

    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) {
        printf("open /dev/mem failed: %s\n", strerror(errno));
        return 2;
    }

    void* m = mmap(NULL, maplen, PROT_READ | PROT_WRITE, MAP_SHARED, fd, aligned);
    if (m == MAP_FAILED) {
        printf("mmap failed: errno=%d (%s)\n", errno, strerror(errno));
        close(fd);
        return 3;
    }

    printf("mmap succeeded: mapped=%p (requested %p)\n", m, (void*)((char*)m + delta));

    munmap(m, maplen);
    close(fd);
    return 0;
}
