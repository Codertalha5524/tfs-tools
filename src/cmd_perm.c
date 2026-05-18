#include "tfs_tools.h"

int cmd_chmod(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t mode = strtol(argv[2], NULL, 8);
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[3], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    inode.mode = (inode.mode & 0xF000) | (mode & 0xFFF);
    inode.ctime = time(NULL);
    tfs_inode_write(fs, ino, &inode);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_chown(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t uid = atoul(argv[2]);
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[3], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    inode.uid = uid;
    inode.ctime = time(NULL);
    tfs_inode_write(fs, ino, &inode);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_chgrp(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t gid = atoul(argv[2]);
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[3], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    inode.gid = gid;
    inode.ctime = time(NULL);
    tfs_inode_write(fs, ino, &inode);
    tfs_umount(fs);
    free(fs);
    return 0;
}
