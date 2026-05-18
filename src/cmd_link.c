#include "tfs_tools.h"

int cmd_link(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t target_ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &target_ino) < 0) {
        fprintf(stderr, "Not found: %s\n", argv[2]);
        tfs_umount(fs); free(fs); return 1;
    }

    char dir_path[TFS_MAX_NAME], name[TFS_MAX_NAME];
    split_path(argv[3], dir_path, name);
    uint32_t dir_ino;
    path_walk(fs, fs->sb.root_inode, dir_path, &dir_ino);

    int ret = tfs_link(fs, dir_ino, name, target_ino, 0);
    if (ret < 0) fprintf(stderr, "Cannot link %s\n", argv[3]);
    tfs_umount(fs);
    free(fs);
    return (ret < 0) ? 1 : 0;
}

int cmd_hardlink(int argc, char **argv)
{
    return cmd_link(argc, argv);
}

int cmd_ln(int argc, char **argv)
{
    return cmd_link(argc, argv);
}

int cmd_symlink(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    const char *target = argv[2];
    char dir_path[TFS_MAX_NAME], name[TFS_MAX_NAME];
    split_path(argv[3], dir_path, name);
    uint32_t dir_ino;
    path_walk(fs, fs->sb.root_inode, dir_path, &dir_ino);

    int fd = tfs_creat(fs, dir_ino, name);
    if (fd < 0) { fprintf(stderr, "Cannot create symlink\n"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, fd, &inode);
    inode.mode = (TFS_FT_SYMLINK << 12) | 0777;
    uint32_t len = strlen(target);
    tfs_write_data(fs, &inode, (uint8_t *)target, len, 0);
    inode.size = len;
    tfs_inode_write(fs, fd, &inode);
    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_readlink(int argc, char **argv)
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
    uint8_t *buf = malloc(inode.size + 1);
    tfs_read_data(fs, &inode, buf, inode.size, 0);
    buf[inode.size] = 0;
    printf("%s\n", (char *)buf);
    free(buf);
    tfs_umount(fs);
    free(fs);
    return 0;
}
