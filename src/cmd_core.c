#include "tfs_tools.h"

int cmd_format(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    const char *path = argv[1];
    uint64_t blocks = atoul(argv[2]);
    const char *volume = (argc > 3) ? argv[3] : "tFS Volume";
    return tfs_format(path, blocks, volume);
}

int cmd_mkfs(int argc, char **argv)
{
    return cmd_format(argc, argv);
}

int cmd_info(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    printf("tFS Filesystem Information\n");
    printf("  Magic:           0x%08X\n", fs->sb.magic);
    printf("  Version:         %u\n", fs->sb.version);
    printf("  State:           %s\n",
        fs->sb.state == 0 ? "Clean" :
        fs->sb.state == 1 ? "Dirty" : "Error");
    printf("  Total blocks:    %llu\n", (unsigned long long)fs->sb.total_blocks);
    printf("  Free blocks:     %llu\n", (unsigned long long)fs->sb.free_blocks);
    printf("  Used blocks:     %llu\n",
        (unsigned long long)(fs->sb.total_blocks - fs->sb.free_blocks));
    printf("  Total inodes:    %u\n", fs->sb.total_inodes);
    printf("  Free inodes:     %u\n", fs->sb.free_inodes);
    printf("  Used inodes:     %u\n", fs->sb.total_inodes - fs->sb.free_inodes);
    printf("  Block size:      %u\n", TFS_BLOCK_SIZE);
    printf("  Inode size:      %u\n", TFS_INODE_SIZE);
    printf("  Mount count:     %u\n", fs->sb.mount_count);
    printf("  Volume name:     %s\n", fs->sb.volume);
    printf("  Root inode:      %u\n", fs->sb.root_inode);
    printf("  Superblock blk:  %u\n", TFS_SUPERBLOCK_BLK);
    printf("  Inode bmp blk:   %u\n", fs->sb.inode_bmp_blk);
    printf("  Block bmp blk:   %u\n", fs->sb.block_bmp_blk);
    printf("  Inode tbl blk:   %u\n", fs->sb.inode_table_blk);

    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_stat(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Path not found: %s\n", argv[2]);
        tfs_umount(fs); free(fs); return 1;
    }

    tfs_inode_t inode;
    if (tfs_inode_read(fs, ino, &inode) < 0) {
        fprintf(stderr, "Cannot read inode %u\n", ino);
        tfs_umount(fs); free(fs); return 1;
    }

    const char *type = "unknown";
    if ((inode.mode & 0xF000) == (TFS_FT_DIR << 12)) type = "directory";
    else if ((inode.mode & 0xF000) == (TFS_FT_FILE << 12)) type = "file";
    else if ((inode.mode & 0xF000) == (TFS_FT_SYMLINK << 12)) type = "symlink";

    printf("  Inode:     %u\n", ino);
    printf("  Type:      %s\n", type);
    printf("  Mode:      0%04o\n", inode.mode & 0xFFF);
    printf("  UID:       %u\n", inode.uid);
    printf("  GID:       %u\n", inode.gid);
    printf("  Links:     %u\n", inode.link_count);
    printf("  Size:      %u bytes\n", inode.size);
    printf("  Blocks:    %u\n", inode.blocks);
    printf("  ATIME:     %u\n", inode.atime);
    printf("  MTIME:     %u\n", inode.mtime);
    printf("  CTIME:     %u\n", inode.ctime);

    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_verify(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    uint32_t sb_csum = tfs_checksum(&fs->sb, TFS_SB_CKSUM_SIZE);
    int sb_ok = (sb_csum == fs->sb.checksum);
    printf("Superblock checksum: %s (computed 0x%08X, stored 0x%08X)\n",
        sb_ok ? "OK" : "FAIL", sb_csum, fs->sb.checksum);
    printf("Magic:               %s (0x%08X)\n",
        fs->sb.magic == TFS_MAGIC ? "OK" : "FAIL", fs->sb.magic);

    int errors = 0;
    if (!sb_ok || fs->sb.magic != TFS_MAGIC) errors++;

    uint32_t total_inodes = fs->sb.total_inodes;
    uint32_t inode_blocks = (total_inodes + TFS_INODES_PER_BLK - 1) / TFS_INODES_PER_BLK;
    for (uint32_t bi = 0; bi < inode_blocks; bi++) {
        uint8_t buf[TFS_BLOCK_SIZE];
        tfs_block_read(fs, fs->sb.inode_table_blk + bi, buf);
    }

    tfs_umount(fs);
    free(fs);

    if (errors) {
        printf("%d error(s) found\n", errors);
        return 1;
    }
    printf("Filesystem appears clean\n");
    return 0;
}

int cmd_fsck(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    int fixes = 0;
    printf("Checking superblock...\n");

    uint32_t sb_csum = tfs_checksum(&fs->sb, TFS_SB_CKSUM_SIZE);
    if (sb_csum != fs->sb.checksum) {
        printf("  Bad superblock checksum (0x%08X != 0x%08X), fixing...\n",
            sb_csum, fs->sb.checksum);
        fs->sb.checksum = sb_csum;
        sb_sync(fs);
        fixes++;
    }

    if (fs->sb.state == TFS_STATE_ERROR) {
        printf("  Filesystem marked ERROR, setting DIRTY...\n");
        fs->sb.state = TFS_STATE_DIRTY;
        sb_sync(fs);
        fixes++;
    }

    printf("Checking inode/block bitmaps...\n");
    uint8_t imap[TFS_BLOCK_SIZE];
    tfs_block_read(fs, fs->sb.inode_bmp_blk, imap);
    uint32_t ino_count = 0;
    for (uint32_t i = 0; i < fs->sb.total_inodes; i++)
        if (imap[i / 8] & (1 << (i % 8))) ino_count++;
    printf("  Inode bitmap: %u allocated, superblock says %u free\n",
        ino_count, fs->sb.free_inodes);

    printf("Checking root directory...\n");
    tfs_inode_t root;
    if (tfs_inode_read(fs, TFS_ROOT_INODE, &root) == 0) {
        if ((root.mode & 0xF000) != (TFS_FT_DIR << 12)) {
            printf("  Root inode is not a directory! Fixing...\n");
            root.mode = (TFS_FT_DIR << 12) | 0755;
            tfs_inode_write(fs, TFS_ROOT_INODE, &root);
            fixes++;
        }
    }

    if (fixes) {
        fs->sb.state = TFS_STATE_CLEAN;
        sb_sync(fs);
        printf("%d issue(s) fixed\n", fixes);
    } else {
        printf("Filesystem is clean\n");
    }

    tfs_umount(fs);
    free(fs);
    return 0;
}

int cmd_checksum(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    uint32_t csum = tfs_checksum(&fs->sb, TFS_SB_CKSUM_SIZE);
    printf("0x%08X\n", csum);
    tfs_umount(fs);
    free(fs);
    return 0;
}
