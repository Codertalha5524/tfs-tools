#include "tfs_tools.h"

int cmd_recover(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    printf("Scanning for recoverable inodes...\n");
    int recovered = 0;

    uint8_t ibmp[TFS_BLOCK_SIZE], bbmp[TFS_BLOCK_SIZE];
    tfs_block_read(fs, fs->sb.inode_bmp_blk, ibmp);
    tfs_block_read(fs, fs->sb.block_bmp_blk, bbmp);

    uint32_t total = fs->sb.total_inodes;
    for (uint32_t i = TFS_ROOT_INODE + 1; i < total; i++) {
        if (ibmp[i / 8] & (1 << (i % 8))) {
            tfs_inode_t inode;
            if (tfs_inode_read(fs, i, &inode) == 0 && inode.size > 0) {
                char name[64];
                snprintf(name, sizeof(name), "recovered_%u", i);
                tfs_link(fs, fs->sb.root_inode, name, i, 0);
                printf("  Recovered inode %u -> /%s (%u bytes)\n", i, name, inode.size);
                recovered++;
            }
        }
    }

    if (!recovered) printf("No recoverable files found.\n");
    else printf("Recovered %d file(s) to root directory.\n", recovered);

    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_lost(int argc, char **argv)
{
    return cmd_recover(argc, argv);
}

int cmd_defrag(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint8_t bbmp[TFS_BLOCK_SIZE];
    tfs_block_read(fs, fs->sb.block_bmp_blk, bbmp);

    uint32_t defragged = 0;
    uint32_t total = fs->sb.total_inodes;

    for (uint32_t i = TFS_ROOT_INODE; i < total; i++) {
        uint8_t ibmp[TFS_BLOCK_SIZE];
        tfs_block_read(fs, fs->sb.inode_bmp_blk, ibmp);
        if (!(ibmp[i / 8] & (1 << (i % 8)))) continue;

        tfs_inode_t inode;
        if (tfs_inode_read(fs, i, &inode) < 0) continue;

        uint32_t nblocks = (inode.size + TFS_BLOCK_SIZE - 1) / TFS_BLOCK_SIZE;
        if (nblocks <= 1) continue;

        uint32_t prev_blk = 0;
        int need_defrag = 0;
        for (uint32_t j = 0; j < nblocks && j < TFS_DIRECT_BLOCKS; j++) {
            if (inode.u.ptr.direct[j] == 0) break;
            if (prev_blk && inode.u.ptr.direct[j] != prev_blk + 1) { need_defrag = 1; break; }
            prev_blk = inode.u.ptr.direct[j];
        }
        if (!need_defrag) continue;

        uint32_t new_blk = 1;
        for (uint32_t j = 0; j < nblocks && j < TFS_DIRECT_BLOCKS; j++) {
            while (new_blk < fs->sb.total_blocks &&
                   (bbmp[new_blk / 8] & (1 << (new_blk % 8)))) new_blk++;
            if (new_blk >= fs->sb.total_blocks) break;

            if (inode.u.ptr.direct[j] != 0 && inode.u.ptr.direct[j] != new_blk) {
                uint8_t data[TFS_BLOCK_SIZE];
                tfs_block_read(fs, inode.u.ptr.direct[j], data);
                tfs_block_write(fs, new_blk, data);
                bbmp[inode.u.ptr.direct[j] / 8] &= ~(1 << (inode.u.ptr.direct[j] % 8));
                bbmp[new_blk / 8] |= (1 << (new_blk % 8));
                for (uint32_t k = 0; k < TFS_DIRECT_BLOCKS; k++)
                    if (inode.u.ptr.direct[k] == inode.u.ptr.direct[j])
                        inode.u.ptr.direct[k] = new_blk;
            }
            new_blk++;
        }
        tfs_inode_write(fs, i, &inode);
        tfs_block_write(fs, fs->sb.block_bmp_blk, bbmp);
        defragged++;
    }

    printf("Defragmented %u inodes\n", defragged);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_sync(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    sb_sync(fs);
    printf("Superblock synced\n");
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_clone(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    const char *out = argv[2];
    int fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { fprintf(stderr, "Cannot create %s\n", out); tfs_umount(fs); free(fs); return 1; }

    uint64_t total_bytes = fs->sb.total_blocks * TFS_BLOCK_SIZE;
    uint8_t *buf = malloc(TFS_BLOCK_SIZE);
    for (uint64_t i = 0; i < total_bytes; i += TFS_BLOCK_SIZE) {
        tfs_block_read(fs, i / TFS_BLOCK_SIZE, buf);
        write(fd, buf, TFS_BLOCK_SIZE);
    }
    close(fd);
    printf("Cloned to %s (%llu bytes)\n", out, (unsigned long long)total_bytes);
    free(buf);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_scrub(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint8_t bbmp[TFS_BLOCK_SIZE];
    tfs_block_read(fs, fs->sb.block_bmp_blk, bbmp);

    int bad = 0, ok = 0;
    uint8_t buf[TFS_BLOCK_SIZE];
    for (uint64_t i = 0; i < fs->sb.total_blocks; i++) {
        if (!(bbmp[i / 8] & (1 << (i % 8)))) continue;
        if (tfs_block_read(fs, i, buf) == 0) ok++;
        else { printf("Bad block: %llu\n", (unsigned long long)i); bad++; }
    }
    printf("Scrubbed: %d OK, %d bad\n", ok, bad);
    tfs_umount(fs); free(fs);
    return bad ? 1 : 0;
}

int cmd_zero(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint8_t zero[TFS_BLOCK_SIZE];
    memset(zero, 0, TFS_BLOCK_SIZE);
    for (uint64_t i = 0; i < fs->sb.total_blocks; i++)
        tfs_block_write(fs, i, zero);

    fs->sb.magic = TFS_MAGIC;
    fs->sb.state = TFS_STATE_CLEAN;
    fs->sb.total_blocks = 0;
    fs->sb.free_blocks = 0;
    fs->sb.total_inodes = 0;
    fs->sb.free_inodes = 0;
    sb_sync(fs);
    printf("Zeroed %llu blocks\n", (unsigned long long)fs->sb.total_blocks);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_fill(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint8_t val = (argc > 2) ? (uint8_t)atoi(argv[2]) : 0xFF;
    uint8_t buf[TFS_BLOCK_SIZE];
    memset(buf, val, TFS_BLOCK_SIZE);
    for (uint64_t i = 0; i < fs->sb.total_blocks; i++)
        tfs_block_write(fs, i, buf);
    printf("Filled %llu blocks with 0x%02X\n", (unsigned long long)fs->sb.total_blocks, val);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_random(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;

    uint8_t buf[TFS_BLOCK_SIZE];
    srand(time(NULL));
    for (uint64_t i = 0; i < fs->sb.total_blocks; i++) {
        for (uint32_t j = 0; j < TFS_BLOCK_SIZE / 4; j++)
            ((uint32_t *)buf)[j] = rand();
        tfs_block_write(fs, i, buf);
    }
    printf("Filled %llu blocks with random data\n", (unsigned long long)fs->sb.total_blocks);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_journal(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    (void)argc; (void)argv;
    printf("Journal: not implemented (tFS has no journal)\n");
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_snapshot(int argc, char **argv)
{
    return cmd_clone(argc, argv);
}
