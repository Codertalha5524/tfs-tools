#include "tfs_tools.h"

int cmd_superblock(int argc, char **argv)
{
    return cmd_info(argc, argv);
}

int cmd_bmpshow(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    const char *which = (argc > 2) ? argv[2] : "both";
    if (!strcmp(which, "inode") || !strcmp(which, "both")) {
        uint8_t bmp[TFS_BLOCK_SIZE];
        tfs_block_read(fs, fs->sb.inode_bmp_blk, bmp);
        printf("Inode bitmap [%u]:\n", fs->sb.inode_bmp_blk);
        print_bitmap(bmp, fs->sb.total_inodes);
    }
    if (!strcmp(which, "block") || !strcmp(which, "both")) {
        uint8_t bmp[TFS_BLOCK_SIZE];
        tfs_block_read(fs, fs->sb.block_bmp_blk, bmp);
        printf("Block bitmap [%u]:\n", fs->sb.block_bmp_blk);
        print_bitmap(bmp, (uint32_t)fs->sb.total_blocks);
    }
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_blockdump(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint32_t blk = atoul(argv[2]);
    uint8_t buf[TFS_BLOCK_SIZE];
    if (tfs_block_read(fs, blk, buf) < 0) {
        fprintf(stderr, "Cannot read block %u\n", blk);
        tfs_umount(fs); free(fs); return 1;
    }
    hex_dump(buf, TFS_BLOCK_SIZE);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_inodedump(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint32_t ino = atoul(argv[2]);
    tfs_inode_t inode;
    if (tfs_inode_read(fs, ino, &inode) < 0) {
        fprintf(stderr, "Cannot read inode %u\n", ino);
        tfs_umount(fs); free(fs); return 1;
    }
    uint32_t nblocks = (inode.size + TFS_BLOCK_SIZE - 1) / TFS_BLOCK_SIZE;
    printf("Inode     : %u\n", ino);
    printf("Mode      : 0%04o\n", inode.mode);
    printf("UID       : %u\n", inode.uid);
    printf("GID       : %u\n", inode.gid);
    printf("Links     : %u\n", inode.link_count);
    printf("Size      : %u\n", inode.size);
    printf("Blocks    : %u (logical: %u)\n", inode.blocks, nblocks);
    printf("ATIME     : %u\n", inode.atime);
    printf("MTIME     : %u\n", inode.mtime);
    printf("CTIME     : %u\n", inode.ctime);
    for (int i = 0; i < TFS_DIRECT_BLOCKS; i++)
        printf("  direct[%d]: %u\n", i, inode.u.ptr.direct[i]);

    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_dentdump(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint32_t dir_ino = atoul(argv[2]);
    uint32_t off = 0;
    tfs_dentry_t dent;
    printf("Directory entries in inode %u:\n", dir_ino);
    while (tfs_readdir(fs, dir_ino, &off, &dent) == 0) {
        char name[256];
        memcpy(name, dent.name, dent.name_len);
        name[dent.name_len] = 0;
        printf("  ino=%u type=%u name_len=%u name='%s'\n",
            dent.inode, dent.file_type, dent.name_len, name);
    }
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_dirblocks(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint32_t dir_ino = atoul(argv[2]);
    tfs_inode_t inode;
    tfs_inode_read(fs, dir_ino, &inode);

    uint32_t off = 0;
    tfs_dentry_t dent;
    printf("Directory blocks for inode %u:\n", dir_ino);
    while (tfs_readdir(fs, dir_ino, &off, &dent) == 0)
        printf("  %.*s -> inode %u\n", dent.name_len, dent.name, dent.inode);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_bitmapstats(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint8_t ibmp[TFS_BLOCK_SIZE], bbmp[TFS_BLOCK_SIZE];
    tfs_block_read(fs, fs->sb.inode_bmp_blk, ibmp);
    tfs_block_read(fs, fs->sb.block_bmp_blk, bbmp);

    uint32_t i_used = 0, b_used = 0;
    for (uint32_t i = 0; i < fs->sb.total_inodes; i++)
        if (ibmp[i / 8] & (1 << (i % 8))) i_used++;
    for (uint64_t i = 0; i < fs->sb.total_blocks; i++)
        if (bbmp[i / 8] & (1 << (i % 8))) b_used++;

    printf("Inode bitmap: %u used / %u total (%.1f%%)\n",
        i_used, fs->sb.total_inodes,
        100.0 * i_used / fs->sb.total_inodes);
    printf("Block bitmap: %llu used / %llu total (%.1f%%)\n",
        (unsigned long long)b_used, (unsigned long long)fs->sb.total_blocks,
        100.0 * b_used / fs->sb.total_blocks);
    printf("Superblock free_blocks: %llu, free_inodes: %u\n",
        (unsigned long long)fs->sb.free_blocks, fs->sb.free_inodes);
    printf("Computed free_blocks: %llu, free_inodes: %u\n",
        (unsigned long long)(fs->sb.total_blocks - b_used),
        fs->sb.total_inodes - i_used);

    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_walkblocks(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);

    printf("Block list for inode %u:\n", ino);
    for (int i = 0; i < TFS_DIRECT_BLOCKS; i++) {
        if (inode.u.ptr.direct[i] == 0) break;
        printf("  direct[%d]: block %u\n", i, inode.u.ptr.direct[i]);
    }
    if (inode.indirect) {
        printf("  indirect block: %u\n", inode.indirect);
        uint32_t indir[256];
        tfs_block_read(fs, inode.indirect, (uint8_t *)indir);
        uint32_t count = (inode.size + TFS_BLOCK_SIZE - 1) / TFS_BLOCK_SIZE;
        if (count > 10) count -= 10;
        else count = 0;
        for (uint32_t i = 0; i < count && i < 256; i++) {
            if (indir[i] == 0) break;
            printf("    indirect[%u]: block %u\n", i, indir[i]);
        }
    }
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_dump(int argc, char **argv)
{
    return cmd_hexdump(argc, argv);
}

int cmd_dumpblocks(int argc, char **argv)
{
    return cmd_blockdump(argc, argv);
}

int cmd_fragment(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    const char *path = (argc > 2) ? argv[2] : "/";
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    uint32_t nblocks = (inode.size + TFS_BLOCK_SIZE - 1) / TFS_BLOCK_SIZE;
    int gaps = 0;
    for (uint32_t i = 1; i < nblocks && i < TFS_DIRECT_BLOCKS; i++) {
        if (inode.u.ptr.direct[i] && inode.u.ptr.direct[i-1] &&
            inode.u.ptr.direct[i] != inode.u.ptr.direct[i-1] + 1) gaps++;
    }
    printf("Inode %u: %u blocks, %d gaps (%.0f%% fragmented)\n",
        ino, nblocks, gaps,
        nblocks > 1 ? 100.0 * gaps / (nblocks - 1) : 0.0);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_sbpatch(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint32_t offset = atoul(argv[2]);
    uint32_t value = atoul(argv[3]);
    uint8_t *sb = (uint8_t *)&fs->sb;
    if (offset + 4 > sizeof(tfs_superblock_t)) {
        fprintf(stderr, "Offset out of range\n");
        tfs_umount(fs); free(fs); return 1;
    }
    *(uint32_t *)(sb + offset) = value;
    sb_sync(fs);
    printf("Patched superblock at offset %u with 0x%08X\n", offset, value);
    tfs_umount(fs); free(fs);
    return 0;
}
