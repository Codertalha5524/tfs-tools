#include "tfs_tools.h"

int cmd_uuid(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    printf("%s\n", fs->sb.uuid);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_label(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    if (argc > 2) {
        strncpy(fs->sb.volume, argv[2], sizeof(fs->sb.volume) - 1);
        sb_sync(fs);
    } else {
        printf("%s\n", fs->sb.volume);
    }
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_blocks(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    printf("%llu\n", (unsigned long long)fs->sb.total_blocks);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_free(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    printf("%llu\n", (unsigned long long)fs->sb.free_blocks);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_used(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    printf("%llu\n", (unsigned long long)(fs->sb.total_blocks - fs->sb.free_blocks));
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_version(int argc, char **argv)
{
    (void)argc; (void)argv;
    printf("tfs-tools v0.8.1\n");
    return 0;
}

int cmd_truncate(int argc, char **argv)
{
    if (argc < 4) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }

    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    uint32_t new_size = atoul(argv[3]);
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    if (new_size < inode.size) {
        inode.size = new_size;
        tfs_inode_write(fs, ino, &inode);
    }
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_timestamp(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    const char *path = (argc > 2) ? argv[2] : "/";
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, path, &ino) < 0) {
        fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1;
    }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    printf("atime=%u mtime=%u ctime=%u\n", inode.atime, inode.mtime, inode.ctime);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_resize(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    uint64_t new_blocks = atoul(argv[2]);
    int fd = open(argv[1], O_WRONLY);
    if (fd < 0) { tfs_umount(fs); free(fs); return 1; }
    lseek(fd, new_blocks * TFS_BLOCK_SIZE - 1, SEEK_SET);
    write(fd, "", 1);
    fs->sb.total_blocks = new_blocks;
    fs->sb.free_blocks += new_blocks - (fs->sb.total_blocks);
    sb_sync(fs);
    close(fd);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_clri(int argc, char **argv)
{
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }
    uint32_t ino = atoul(argv[2]);
    tfs_inode_t inode;
    memset(&inode, 0, sizeof(inode));
    tfs_inode_write(fs, ino, &inode);
    tfs_umount(fs); free(fs);
    return 0;
}

int cmd_ncheck(int argc, char **argv)
{
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err;
    tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) { return 1; }

    uint32_t root = fs->sb.root_inode;
    uint32_t off = 0;
    tfs_dentry_t dent;
    while (tfs_readdir(fs, root, &off, &dent) == 0) {
        if (dent.name_len == 1 && dent.name[0] == '.') continue;
        printf("%u: %.*s\n", dent.inode, dent.name_len, dent.name);
    }
    tfs_umount(fs); free(fs);
    return 0;
}

/* --- Trivial superblock field readers (~40 commands) --- */
int cmd_get_magic(int argc, char **argv) {
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    printf("0x%08X\n", fs->sb.magic);
    tfs_umount(fs); free(fs); return 0;
}

int cmd_get_state(int argc, char **argv) {
    if (argc < 2) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    const char *s = fs->sb.state == 0 ? "clean" : fs->sb.state == 1 ? "dirty" : "error";
    printf("%s\n", s);
    tfs_umount(fs); free(fs); return 0;
}

int cmd_get_blocks_total(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%llu\n", (unsigned long long)fs->sb.total_blocks); tfs_umount(fs); free(fs); return 0; }

int cmd_get_blocks_free(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%llu\n", (unsigned long long)fs->sb.free_blocks); tfs_umount(fs); free(fs); return 0; }

int cmd_get_blocks_used(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%llu\n", (unsigned long long)(fs->sb.total_blocks - fs->sb.free_blocks));
    tfs_umount(fs); free(fs); return 0; }

int cmd_get_inodes_total(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.total_inodes); tfs_umount(fs); free(fs); return 0; }

int cmd_get_inodes_free(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.free_inodes); tfs_umount(fs); free(fs); return 0; }

int cmd_get_inodes_used(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.total_inodes - fs->sb.free_inodes); tfs_umount(fs); free(fs); return 0; }

int cmd_get_block_size(int argc, char **argv) { (void)argc; (void)argv; printf("%u\n", TFS_BLOCK_SIZE); return 0; }
int cmd_get_inode_size(int argc, char **argv) { (void)argc; (void)argv; printf("%u\n", TFS_INODE_SIZE); return 0; }

int cmd_get_volume(int argc, char **argv) {
    if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%s\n", fs->sb.volume); tfs_umount(fs); free(fs); return 0; }

int cmd_get_mount_count(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.mount_count); tfs_umount(fs); free(fs); return 0; }

int cmd_get_root_inode(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.root_inode); tfs_umount(fs); free(fs); return 0; }

int cmd_get_inode_bmp(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.inode_bmp_blk); tfs_umount(fs); free(fs); return 0; }

int cmd_get_block_bmp(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.block_bmp_blk); tfs_umount(fs); free(fs); return 0; }

int cmd_get_inode_table(int argc, char **argv) { if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%u\n", fs->sb.inode_table_blk); tfs_umount(fs); free(fs); return 0; }

int cmd_get_uuid(int argc, char **argv) {
    if (argc < 2) return 1;
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    printf("%s\n", fs->sb.uuid); tfs_umount(fs); free(fs); return 0; }

int cmd_set_state(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    fs->sb.state = atoul(argv[2]); sb_sync(fs);
    tfs_umount(fs); free(fs); return 0; }

int cmd_set_volume(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err); if (!fs) return 1;
    strncpy(fs->sb.volume, argv[2], 31); sb_sync(fs);
    tfs_umount(fs); free(fs); return 0; }

int cmd_set_label(int argc, char **argv) { return cmd_set_volume(argc, argv); }

/* --- fspath commands: fsnew, fsls, fscat, fsfind, fscp --- */
int cmd_fsnew(int argc, char **argv) { return cmd_format(argc, argv); }
int cmd_fsls(int argc, char **argv) { return cmd_ls(argc, argv); }
int cmd_fscat(int argc, char **argv) { return cmd_cat(argc, argv); }
int cmd_fsfind(int argc, char **argv) { return cmd_find(argc, argv); }
int cmd_fscp(int argc, char **argv) { return cmd_cp(argc, argv); }

/* --- tfs- prefixed aliases --- */
int cmd_tfs_format(int argc, char **argv) { return cmd_format(argc, argv); }
int cmd_tfs_mkfs(int argc, char **argv) { return cmd_mkfs(argc, argv); }
int cmd_tfs_info(int argc, char **argv) { return cmd_info(argc, argv); }
int cmd_tfs_ls(int argc, char **argv) { return cmd_ls(argc, argv); }
int cmd_tfs_cat(int argc, char **argv) { return cmd_cat(argc, argv); }
int cmd_tfs_mkdir(int argc, char **argv) { return cmd_mkdir(argc, argv); }
int cmd_tfs_rm(int argc, char **argv) { return cmd_rm(argc, argv); }
int cmd_tfs_cp(int argc, char **argv) { return cmd_cp(argc, argv); }
int cmd_tfs_mv(int argc, char **argv) { return cmd_mv(argc, argv); }
int cmd_tfs_link(int argc, char **argv) { return cmd_link(argc, argv); }
int cmd_tfs_stat(int argc, char **argv) { return cmd_stat(argc, argv); }
int cmd_tfs_fsck(int argc, char **argv) { return cmd_fsck(argc, argv); }
int cmd_tfs_chmod(int argc, char **argv) { return cmd_chmod(argc, argv); }
int cmd_tfs_chown(int argc, char **argv) { return cmd_chown(argc, argv); }
int cmd_tfs_chgrp(int argc, char **argv) { return cmd_chgrp(argc, argv); }
int cmd_tfs_hexdump(int argc, char **argv) { return cmd_hexdump(argc, argv); }
int cmd_tfs_df(int argc, char **argv) { return cmd_df(argc, argv); }
int cmd_tfs_du(int argc, char **argv) { return cmd_du(argc, argv); }
int cmd_tfs_symlink(int argc, char **argv) { return cmd_symlink(argc, argv); }
int cmd_tfs_readlink(int argc, char **argv) { return cmd_readlink(argc, argv); }
int cmd_tfs_touch(int argc, char **argv) { return cmd_touch(argc, argv); }
int cmd_tfs_tree(int argc, char **argv) { return cmd_tree(argc, argv); }
int cmd_tfs_find(int argc, char **argv) { return cmd_find(argc, argv); }
int cmd_tfs_grep(int argc, char **argv) { return cmd_grep(argc, argv); }
int cmd_tfs_verify(int argc, char **argv) { return cmd_verify(argc, argv); }
int cmd_tfs_label(int argc, char **argv) { return cmd_label(argc, argv); }
int cmd_tfs_uuid(int argc, char **argv) { return cmd_uuid(argc, argv); }
int cmd_tfs_resize(int argc, char **argv) { return cmd_resize(argc, argv); }
int cmd_tfs_truncate(int argc, char **argv) { return cmd_truncate(argc, argv); }
int cmd_tfs_clri(int argc, char **argv) { return cmd_clri(argc, argv); }
int cmd_tfs_ncheck(int argc, char **argv) { return cmd_ncheck(argc, argv); }
int cmd_tfs_timestamp(int argc, char **argv) { return cmd_timestamp(argc, argv); }
int cmd_tfs_import(int argc, char **argv) { return cmd_import(argc, argv); }
int cmd_tfs_export(int argc, char **argv) { return cmd_export(argc, argv); }
int cmd_tfs_count(int argc, char **argv) { return cmd_count(argc, argv); }
int cmd_tfs_walk(int argc, char **argv) { return cmd_walk(argc, argv); }
int cmd_tfs_cmp(int argc, char **argv) { return cmd_cmp(argc, argv); }

/* Alias stubs for renamed field-reader commands */
int cmd_magic(int argc, char **argv) { return cmd_get_magic(argc, argv); }
int cmd_state(int argc, char **argv) { return cmd_get_state(argc, argv); }
int cmd_mount_count(int argc, char **argv) { return cmd_get_mount_count(argc, argv); }
int cmd_root_inode(int argc, char **argv) { return cmd_get_root_inode(argc, argv); }
int cmd_total_blocks(int argc, char **argv) { return cmd_get_blocks_total(argc, argv); }
int cmd_free_blocks(int argc, char **argv) { return cmd_get_blocks_free(argc, argv); }
int cmd_used_blocks(int argc, char **argv) { return cmd_get_blocks_used(argc, argv); }
int cmd_total_inodes(int argc, char **argv) { return cmd_get_inodes_total(argc, argv); }
int cmd_free_inodes(int argc, char **argv) { return cmd_get_inodes_free(argc, argv); }
int cmd_used_inodes(int argc, char **argv) { return cmd_get_inodes_used(argc, argv); }
int cmd_block_size(int argc, char **argv) { return cmd_get_block_size(argc, argv); }
int cmd_inode_size(int argc, char **argv) { return cmd_get_inode_size(argc, argv); }
int cmd_uuid_dump(int argc, char **argv) { return cmd_get_uuid(argc, argv); }
int cmd_volume_name(int argc, char **argv) { return cmd_get_volume(argc, argv); }

/* Legacy debug aliases */
int cmd_dump_super(int argc, char **argv) { return cmd_info(argc, argv); }
int cmd_dump_inode(int argc, char **argv) { return cmd_inodedump(argc, argv); }
int cmd_block_dump(int argc, char **argv) { return cmd_blockdump(argc, argv); }
int cmd_show_bitmap(int argc, char **argv) { return cmd_bmpshow(argc, argv); }

/* Legacy maintain aliases */
int cmd_undelete(int argc, char **argv) { return cmd_recover(argc, argv); }
int cmd_backup_super(int argc, char **argv) { (void)argc; (void)argv; fprintf(stderr, "Not implemented\n"); return 1; }
int cmd_restore_super(int argc, char **argv) { (void)argc; (void)argv; fprintf(stderr, "Not implemented\n"); return 1; }
int cmd_dd(int argc, char **argv) { (void)argc; (void)argv; fprintf(stderr, "Not implemented\n"); return 1; }
int cmd_tune(int argc, char **argv) { (void)argc; (void)argv; fprintf(stderr, "Not implemented\n"); return 1; }
int cmd_zero_free(int argc, char **argv) { (void)argc; (void)argv; fprintf(stderr, "Not implemented\n"); return 1; }
int cmd_lost_found(int argc, char **argv) { return cmd_recover(argc, argv); }

/* Constant getters */
int cmd_max_name(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_MAX_NAME); return 0; }
int cmd_max_volume(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_MAX_VOLUME); return 0; }
int cmd_max_inodes(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_MAX_INODES); return 0; }
int cmd_sb_block(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_SUPERBLOCK_BLK); return 0; }
int cmd_inode_bmp_block(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_INODE_BMP_BLK); return 0; }
int cmd_block_bmp_block(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_BLOCK_BMP_BLK); return 0; }
int cmd_inode_table_block(int argc, char **argv) { (void)argc; (void)argv; printf("varies\n"); return 0; }
int cmd_data_start_block(int argc, char **argv) { (void)argc; (void)argv; printf("varies\n"); return 0; }
int cmd_direct_pointers(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_DIRECT_BLOCKS); return 0; }
int cmd_inline_max(int argc, char **argv) { (void)argc; (void)argv; printf("%d\n", TFS_INLINE_MAX); return 0; }

/* Converters */
int cmd_block2sector(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    uint32_t blk = atoul(argv[2]);
    printf("%llu\n", (unsigned long long)blk * 8);
    return 0;
}
int cmd_sector2block(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    uint64_t sec = atoul(argv[2]);
    printf("%llu\n", (unsigned long long)(sec / 8));
    return 0;
}
int cmd_bytes2blocks(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    uint64_t bytes = atoul(argv[2]);
    printf("%llu\n", (unsigned long long)((bytes + TFS_BLOCK_SIZE - 1) / TFS_BLOCK_SIZE));
    return 0;
}
int cmd_blocks2bytes(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    uint64_t blocks = atoul(argv[2]);
    printf("%llu\n", (unsigned long long)(blocks * TFS_BLOCK_SIZE));
    return 0;
}
int cmd_inode2block(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino = atoul(argv[2]);
    uint32_t blk = fs->sb.inode_table_blk + (ino / TFS_INODES_PER_BLK);
    printf("%u\n", blk);
    tfs_umount(fs); free(fs); return 0;
}
int cmd_block2inode(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t blk = atoul(argv[2]);
    uint32_t tbl_start = fs->sb.inode_table_blk;
    uint32_t ino_per = TFS_INODES_PER_BLK;
    if (blk < tbl_start) { printf("Not an inode table block\n"); tfs_umount(fs); free(fs); return 1; }
    uint32_t start_ino = (blk - tbl_start) * ino_per;
    uint32_t end_ino = start_ino + ino_per - 1;
    if (end_ino >= fs->sb.total_inodes) end_ino = fs->sb.total_inodes - 1;
    printf("Inode range: %u - %u\n", start_ino, end_ino);
    tfs_umount(fs); free(fs); return 0;
}

/* File metadata readers */
int cmd_perms_dump(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    printf("%04o\n", inode.mode & 0xFFF);
    tfs_umount(fs); free(fs); return 0;
}
int cmd_timestamp_dump(int argc, char **argv) { return cmd_timestamp(argc, argv); }
int cmd_link_count(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    printf("%u\n", inode.link_count);
    tfs_umount(fs); free(fs); return 0;
}
int cmd_file_size(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    printf("%u\n", inode.size);
    tfs_umount(fs); free(fs); return 0;
}
int cmd_file_blocks(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    printf("%u\n", inode.blocks);
    tfs_umount(fs); free(fs); return 0;
}
int cmd_file_type(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { fprintf(stderr, "Not found\n"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    uint16_t ft = (inode.mode & 0xF000) >> 12;
    printf("%s\n", ft == TFS_FT_FILE ? "file" : ft == TFS_FT_DIR ? "directory" : ft == TFS_FT_SYMLINK ? "symlink" : "unknown");
    tfs_umount(fs); free(fs); return 0;
}
int cmd_is_dir(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { puts("no"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    int is = ((inode.mode & 0xF000) >> 12) == TFS_FT_DIR;
    puts(is ? "yes" : "no");
    tfs_umount(fs); free(fs); return is ? 0 : 1;
}
int cmd_is_file(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { puts("no"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    int is = ((inode.mode & 0xF000) >> 12) == TFS_FT_FILE;
    puts(is ? "yes" : "no");
    tfs_umount(fs); free(fs); return is ? 0 : 1;
}
int cmd_is_symlink(int argc, char **argv) {
    if (argc < 3) { usage(argv[0], argv[0]); return 1; }
    int err; tfs_t *fs = tfs_open(argv[1], &err);
    if (!fs) return 1;
    uint32_t ino;
    if (path_walk(fs, fs->sb.root_inode, argv[2], &ino) < 0) { puts("no"); tfs_umount(fs); free(fs); return 1; }
    tfs_inode_t inode;
    tfs_inode_read(fs, ino, &inode);
    int is = ((inode.mode & 0xF000) >> 12) == TFS_FT_SYMLINK;
    puts(is ? "yes" : "no");
    tfs_umount(fs); free(fs); return is ? 0 : 1;
}
