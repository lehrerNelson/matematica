/* Fila FIFO em C - Nelson */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>
int fila_push(const char *path, const char *linha) {
    FILE *f = fopen(path, "a");
    if (!f)
        return -1;
    flock(fileno(f), LOCK_EX);
    fputs(linha, f);
    fputc('\n', f);
    fflush(f);
    fsync(fileno(f));
    flock(fileno(f), LOCK_UN);
    fclose(f);
    return 0;
}
int fila_pop(const char *path, char *out, size_t n) {
    FILE *f = fopen(path, "r+");
    if (!f)
        return -1;
    flock(fileno(f), LOCK_EX);
    if (!fgets(out, n, f)) {
        flock(fileno(f), LOCK_UN);
        fclose(f);
        return 0;
    }
    char tmp[4096];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *g = fopen(tmp, "w");
    char buf[1024];
    while (fgets(buf, sizeof buf, f))
        fputs(buf, g);
    fclose(g);
    fclose(f);
    rename(tmp, path);
    return 1;
}
