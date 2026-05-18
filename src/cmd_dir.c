#include "tfs_tools.h"

int cmd_mkdir(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    char dir_path[TFS_MAX_NAME], name[TFS_MAX_NAME];
    split_path(argv[2], dir_path, name);
    uint32_t dir_ino;
    path_walk(fs, fs->sb.root_inode, dir_path, &dir_ino);
    int ret = tfs_mkdir(fs, dir_ino, name);
    if (ret < 0) fprintf(stderr, "Cannot mkdir %s\n", argv[2]);
    tfs_umount(fs);
    free(fs);
    return (ret < 0) ? 1 : 0;
}

int cmd_rmdir(int argc, char **argv)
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
    uint32_t off = 0;
    tfs_dentry_t dent;
    int empty = 1;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.inode && !(dent.name_len == 1 && dent.name[0] == '.') &&
            !(dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.')) {
            empty = 0; break;
        }
    }
    if (!empty) {
        fprintf(stderr, "Directory not empty: %s\n", argv[2]);
        tfs_umount(fs); free(fs); return 1;
    }

    char dir_path[TFS_MAX_NAME], name[TFS_MAX_NAME];
    split_path(argv[2], dir_path, name);
    uint32_t dir_ino;
    path_walk(fs, fs->sb.root_inode, dir_path, &dir_ino);
    int ret = tfs_unlink(fs, dir_ino, name);
    if (ret < 0) fprintf(stderr, "Cannot rmdir %s\n", argv[2]);
    tfs_umount(fs);
    free(fs);
    return (ret < 0) ? 1 : 0;
}

int cmd_du(int argc, char **argv)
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

    tfs_inode_t dir;
    tfs_inode_read(fs, ino, &dir);
    uint32_t total = 0;
    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        if (dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.') continue;
        tfs_inode_t child;
        if (tfs_inode_read(fs, dent.inode, &child) == 0)
            total += child.size;
    }
    printf("%u\t%s\n", total, path);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_df(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint64_t total = fs->sb.total_blocks;
    uint64_t free_b = fs->sb.free_blocks;
    uint64_t used = total - free_b;
    printf("Filesystem     1K-blocks      Used     Available Use%% Mounted\n");
    printf("%-14s %8llu %8llu %12llu %3llu%% %s\n",
        argv[1],
        (unsigned long long)(total * TFS_BLOCK_SIZE / 1024),
        (unsigned long long)(used * TFS_BLOCK_SIZE / 1024),
        (unsigned long long)(free_b * TFS_BLOCK_SIZE / 1024),
        (unsigned long long)(total > 0 ? used * 100 / total : 0),
        "/");
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_count(int argc, char **argv)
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
    int files = 0, dirs = 0;
    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, ino, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        if (dent.name_len == 2 && dent.name[0] == '.' && dent.name[1] == '.') continue;
        tfs_inode_t child;
        if (tfs_inode_read(fs, dent.inode, &child) < 0) continue;
        if ((child.mode & 0xF000) == (TFS_FT_DIR << 12)) dirs++;
        else files++;
    }
    printf("%d files, %d directories\n", files, dirs);
    tfs_umount(fs);
    free(fs);
    return 0;
}
