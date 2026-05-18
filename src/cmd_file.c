#include "tfs_tools.h"

int cmd_ls(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    const char *path = (argc > 2) ? argv[2] : "/";
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Path not found: %s\n", path);
        tfs_umount(fs); free(fs); return 1;
    }

    uint32_t off = 0;
    tfs_dentry_t dent;
    int count = 0;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        tfs_inode_t child;
        if (tfs_inode_read(fs, dent.inode, &child) < 0) continue;
        const char *type = "?";
        if ((child.mode & 0xF000) == (TFS_FT_DIR << 12)) type = "d";
        else if ((child.mode & 0xF000) == (TFS_FT_SYMLINK << 12)) type = "l";
        else type = "-";
        printf("%s%c%c%c %3u %5u %8u  %.*s\n",
            type,
            (child.mode & 4) ? 'r' : '-',
            (child.mode & 2) ? 'w' : '-',
            (child.mode & 1) ? 'x' : '-',
            child.link_count,
            child.size,
            child.blocks,
            dent.name_len, dent.name);
        count++;
    }

    if (count == 0) printf("(empty)\n");
    tfs_umount(fs);
    free(fs);
    return 0;
}

static int tree_print(tfs_t *fs, uint32_t ino, const char *prefix, int max_depth, int depth)
{
    if (max_depth >= 0 && depth > max_depth) return 0;
    int count = 0;
    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        if (dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.') continue;
        printf("%s%s\n", prefix, dent.name);
        count++;
        tfs_inode_t child;
        if (tfs_inode_read(fs, dent.inode, &child) == 0 &&
            (child.mode & 0xF000) == (TFS_FT_DIR << 12)) {
            char new_prefix[512];
            snprintf(new_prefix, sizeof(new_prefix), "%s  ", prefix);
            count += tree_print(fs, dent.inode, new_prefix, max_depth, depth + 1);
        }
    }
    return count;
}

int cmd_tree(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    const char *path = (argc > 2) ? argv[2] : "/";
    int max_depth = (argc > 3) ? atoi(argv[3]) : -1;

    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Path not found\n");
        tfs_umount(fs); free(fs); return 1;
    }

    int n = tree_print(fs, ino, "", max_depth, 0);
    printf("\n%d entries\n", n);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_cat(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Not found: %s\n", argv[2]);
        tfs_umount(fs); free(fs); return 1;
    }

    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    uint8_t *buf = malloc(inode.size + 1);
    if (!buf) { tfs_umount(fs); free(fs); return 1; }
    int n = tfs_read_data(fs, &inode, buf, inode.size, 0);
    buf[n] = 0;
    printf("%s", (char *)buf);
    if (n > 0 && buf[n-1] != '\n') printf("\n");
    free(buf);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_head(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    uint32_t count = (argc > 3) ? atoul(argv[3]) : 10;
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    uint32_t to_read = count;
    if (to_read > inode.size) to_read = inode.size;
    uint8_t *buf = malloc(to_read + 1);
    int n = tfs_read_data(fs, &inode, buf, to_read, 0);
    buf[n] = 0;
    printf("%s", (char *)buf);
    free(buf);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_tail(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    uint32_t count = (argc > 3) ? atoul(argv[3]) : 10;
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    uint32_t offset = (inode.size > count) ? inode.size - count : 0;
    uint32_t to_read = inode.size - offset;
    uint8_t *buf = malloc(to_read + 1);
    int n = tfs_read_data(fs, &inode, buf, to_read, offset);
    buf[n] = 0;
    printf("%s", (char *)buf);
    free(buf);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_hexdump(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    uint32_t size = inode.size;
    uint8_t *buf = malloc(size);
    tfs_read_data(fs, &inode, buf, size, 0);

    for (uint32_t i = 0; i < size; i += 16) {
        printf("%08X  ", i);
        for (int j = 0; j < 16; j++) {
            if (i + j < size) printf("%02X ", buf[i + j]);
            else printf("   ");
            if (j == 7) printf(" ");
        }
        printf(" |");
        for (int j = 0; j < 16; j++) {
            if (i + j < size) {
                char c = buf[i + j];
                printf("%c", (c >= 32 && c < 127) ? c : '.');
            } else printf(" ");
        }
        printf("|\n");
    }
    free(buf);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_cmp(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    uint32_t ino1, ino2;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino1) < 0 ||
        path_walk(fs, fs->sb.root_inode, argv[3], &ino2) < 0) {
        fprintf(stderr, "Path not found\n");
        tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t n1, n2;
    tfs_inode_read(fs, ino1, &n1);
    tfs_inode_read(fs, ino2, &n2);
    if (n1.size != n2.size) {
        printf("Files differ: sizes %u vs %u\n", n1.size, n2.size);
        tfs_umount(fs); free(fs); return 1;
    }
    uint8_t *b1 = malloc(n1.size);
    uint8_t *b2 = malloc(n2.size);
    tfs_read_data(fs, &n1, b1, n1.size, 0);
    tfs_read_data(fs, &n2, b2, n2.size, 0);
    int diff = memcmp(b1, b2, n1.size);
    printf(diff ? "Files differ\n" : "Files are identical\n");
    free(b1); free(b2);
    tfs_umount(fs); free(fs);
    return diff ? 1 : 0;
}

int cmd_mv(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    const char *src = argv[2], *dst = argv[3];
    uint32_t src_ino;
    if (path_walk(fs, fs->sb.root_inode, src, &src_ino) < 0) {
        fprintf(stderr, "Not found: %s\n", src);
        tfs_umount(fs); free(fs); return 1;
    }

    char src_dir_str[TFS_MAX_NAME], src_name[TFS_MAX_NAME];
    char dst_dir_str[TFS_MAX_NAME], dst_name[TFS_MAX_NAME];
    split_path(src, src_dir_str, src_name);
    split_path(dst, dst_dir_str, dst_name);

    uint32_t src_dir, dst_dir;
    path_walk(fs, fs->sb.root_inode, src_dir_str, &src_dir);
    path_walk(fs, fs->sb.root_inode, dst_dir_str, &dst_dir);

    if (src_dir == dst_dir) {
        tfs_link(fs, dst_dir, dst_name, src_ino, 0);
        tfs_unlink(fs, src_dir, src_name);
    } else {
        tfs_link(fs, dst_dir, dst_name, src_ino, 0);
        tfs_unlink(fs, src_dir, src_name);
    }
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_rm(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    char dir_path[TFS_MAX_NAME], name[TFS_MAX_NAME];
    split_path(argv[2], dir_path, name);
    uint32_t dir_ino;
    path_walk(fs, fs->sb.root_inode, dir_path, &dir_ino);
    int ret = tfs_unlink(fs, dir_ino, name);
    if (ret < 0) fprintf(stderr, "Cannot remove %s\n", argv[2]);
    tfs_umount(fs);
    free(fs);
    return ret;
}



int cmd_touch(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    char dir_path[TFS_MAX_NAME], name[TFS_MAX_NAME];
    split_path(argv[2], dir_path, name);
    uint32_t dir_ino;
    path_walk(fs, fs->sb.root_inode, dir_path, &dir_ino);
    int ret = tfs_creat(fs, dir_ino, name);
    if (ret < 0) fprintf(stderr, "Cannot create %s\n", argv[2]);
    tfs_umount(fs);
    free(fs);
    return (ret < 0) ? 1 : 0;
}

int cmd_find(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    const char *path = (argc > 2) ? argv[2] : "/";
    const char *filter = (argc > 3) ? argv[3] : NULL;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }

    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        if (dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.') continue;
        if (filter) {
            if (strstr((char *)dent.name, filter)) printf("%.*s\n", dent.name_len, dent.name);
        } else {
            printf("%.*s\n", dent.name_len, dent.name);
        }
    }
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_grep(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    const char *pattern = argv[2];
    const char *path = argv[3];
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }

    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        if (dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.') continue;

        tfs_inode_t child;
        if (tfs_inode_read(fs, dent.inode, &child) < 0) continue;
        if ((child.mode & 0xF000) != (TFS_FT_FILE << 12)) continue;

        uint8_t *buf = malloc(child.size + 1);
        if (!buf) continue;
        int n = tfs_read_data(fs, &child, buf, child.size, 0);
        buf[n] = 0;
        if (strstr((char *)buf, pattern)) {
            printf("%.*s: match found (%u bytes)\n", dent.name_len, dent.name, child.size);
        }
        free(buf);
    }
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_cp(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    int to_tfs = 0;
    const char *src, *dst;
    if (argc > 4 && strcmp(argv[2], "--to") == 0) {
        to_tfs = 1; src = argv[3]; dst = argv[4];
    } else if (argc > 4 && strcmp(argv[2], "--from") == 0) {
        to_tfs = 0; src = argv[3]; dst = argv[4];
    } else {
        src = argv[2]; dst = argv[3];
    }

    if (to_tfs) {
        FILE *f = fopen(src, "rb");
        if (!f) { fprintf(stderr, "Cannot open host file: %s\n", src); tfs_umount(fs); free(fs); return 1; }
        fseek(f, 0, SEEK_END);
        long fsize = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t *buf = malloc(fsize);
        fread(buf, 1, fsize, f);
        fclose(f);

        char dir[TFS_MAX_NAME], name[TFS_MAX_NAME];
        split_path(dst, dir, name);
        uint32_t dir_ino;
        path_walk(fs, fs->sb.root_inode, dir, &dir_ino);
        int fd = tfs_creat(fs, dir_ino, name);
        if (fd >= 0) {
            tfs_inode_t inode;
            tfs_inode_read(fs, fd, &inode);
            tfs_write_data(fs, &inode, buf, fsize, 0);
            inode.mtime = inode.atime = inode.ctime = time(NULL);
            tfs_inode_write(fs, fd, &inode);
        }
        free(buf);
    } else {
        uint32_t ino;
        if (path_walk(fs, fs->sb.root_inode, src, &ino) < 0) {
            fprintf(stderr, "Not found: %s\n", src);
            tfs_umount(fs); free(fs); return 1;
        }
        tfs_inode_t inode;
        tfs_inode_read(fs, ino, &inode);
        uint8_t *buf = malloc(inode.size);
        tfs_read_data(fs, &inode, buf, inode.size, 0);
        FILE *f = fopen(dst, "wb");
        if (!f) { fprintf(stderr, "Cannot write: %s\n", dst); free(buf); tfs_umount(fs); free(fs); return 1; }
        fwrite(buf, 1, inode.size, f);
        fclose(f);
        free(buf);
    }
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_import(int argc, char **argv)
{
    (void)argc;
    char *new_argv[6];
    int new_argc = 0;
    new_argv[new_argc++] = argv[0];
    new_argv[new_argc++] = argv[1];
    new_argv[new_argc++] = "--to";
    new_argv[new_argc++] = argv[2];
    new_argv[new_argc++] = argv[3];
    new_argv[new_argc] = NULL;
    return cmd_cp(new_argc, new_argv);
}

int cmd_export(int argc, char **argv)
{
    (void)argc;
    char *new_argv[6];
    int new_argc = 0;
    new_argv[new_argc++] = argv[0];
    new_argv[new_argc++] = argv[1];
    new_argv[new_argc++] = "--from";
    new_argv[new_argc++] = argv[2];
    new_argv[new_argc++] = argv[3];
    new_argv[new_argc] = NULL;
    return cmd_cp(new_argc, new_argv);
}

int cmd_walk(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    const char *path = (argc > 2) ? argv[2] : "/";
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }

    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        if (dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.') continue;
        printf("/%.*s\n", dent.name_len, dent.name);
    }
    tfs_umount(fs);
    free(fs);
    return 0;
}
