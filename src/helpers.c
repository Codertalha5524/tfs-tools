#include "tfs_tools.h"

tfs_t *tfs_open(const char *path, int *err)
{
    tfs_t *fs = calloc(1, sizeof(tfs_t));
    if (!fs) { *err = -1; return NULL; }
    if (tfs_mount(fs, path) < 0) {
        free(fs);
        *err = -1;
        return NULL;
    }
    *err = 0;
    return fs;
}

int path_walk(tfs_t *fs, uint32_t dir_ino, const char *path, uint32_t *ino)
{
    if (!path || !path[0]) { *ino = dir_ino; return 0; }
    uint32_t cur = dir_ino;
    while (*path == '/') path++;
    if (!*path) { *ino = cur; return 0; }

    char comp[TFS_MAX_NAME];
    while (*path) {
        int i = 0;
        while (*path && *path != '/' && i < TFS_MAX_NAME - 1)
            comp[i++] = *path++;
        comp[i] = 0;
        while (*path == '/') path++;

        if (comp[0] == 0) continue;
        if (comp[0] == '.' && comp[1] == 0) continue;
        if (comp[0] == '.' && comp[1] == '.' && comp[2] == 0) {
            uint32_t parent;
            if (tfs_lookup(fs, cur, "..", &parent) == 0)
                cur = parent;
            continue;
        }

        if (tfs_lookup(fs, cur, comp, &cur) < 0)
            return -1;
    }
    *ino = cur;
    return 0;
}

void usage(const char *prog, const char *cmd)
{
    fprintf(stderr, "Usage: %s %s <image> [args...]\n", prog, cmd);
}

uint64_t atoul(const char *s)
{
    uint64_t v = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return v;
}

void hex_dump(const uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i += 16) {
        printf("%08X  ", i);
        for (int j = 0; j < 16; j++) {
            if (i + j < len) printf("%02X ", data[i + j]);
            else printf("   ");
            if (j == 7) printf(" ");
        }
        printf(" |");
        for (int j = 0; j < 16; j++) {
            if (i + j < len) {
                char c = data[i + j];
                printf("%c", (c >= 32 && c < 127) ? c : '.');
            } else printf(" ");
        }
        printf("|\n");
    }
}

void print_bitmap(const uint8_t *bmp, uint32_t bits)
{
    uint32_t per_line = 80;
    for (uint32_t i = 0; i < bits; i += per_line) {
        printf("%06X: ", i);
        for (uint32_t j = 0; j < per_line && i + j < bits; j++) {
            printf("%c", (bmp[(i + j) / 8] & (1 << ((i + j) % 8))) ? '1' : '0');
        }
        printf("\n");
    }
}

int split_path(const char *path, char *dir, char *name)
{
    const char *p = path + strlen(path);
    while (p > path && *p != '/') p--;
    if (p == path) {
        strcpy(dir, "/");
        if (*p == '/') p++;
        strcpy(name, p);
    } else {
        int len = p - path;
        memcpy(dir, path, len); dir[len] = 0;
        strcpy(name, p + 1);
    }
    return 0;
}
