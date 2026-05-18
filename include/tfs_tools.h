#ifndef TFS_TOOLS_H
#define TFS_TOOLS_H

#include "tfs.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

typedef struct {
    const char *name;
    int (*func)(int argc, char **argv);
    const char *help;
} cmd_t;

extern cmd_t commands[];
extern int num_cmds;

/* helpers */
tfs_t    *tfs_open(const char *path, int *err);
int       path_walk(tfs_t *fs, uint32_t dir_ino, const char *path, uint32_t *ino);
void      usage(const char *prog, const char *cmd);
uint64_t  atoul(const char *s);
void      hex_dump(const uint8_t *data, uint32_t len);
void      print_bitmap(const uint8_t *bmp, uint32_t bits);
int       split_path(const char *path, char *dir, char *name);

/* --- cmd_core.c --- */
int cmd_format(int, char**);
int cmd_mkfs(int, char**);
int cmd_info(int, char**);
int cmd_stat(int, char**);
int cmd_verify(int, char**);
int cmd_fsck(int, char**);
int cmd_checksum(int, char**);

/* --- cmd_file.c --- */
int cmd_ls(int, char**);
int cmd_tree(int, char**);
int cmd_cat(int, char**);
int cmd_head(int, char**);
int cmd_tail(int, char**);
int cmd_hexdump(int, char**);
int cmd_cmp(int, char**);
int cmd_mv(int, char**);
int cmd_rm(int, char**);
int cmd_touch(int, char**);
int cmd_find(int, char**);
int cmd_grep(int, char**);
int cmd_cp(int, char**);
int cmd_import(int, char**);
int cmd_export(int, char**);
int cmd_walk(int, char**);

/* --- cmd_dir.c --- */
int cmd_mkdir(int, char**);
int cmd_rmdir(int, char**);
int cmd_du(int, char**);
int cmd_df(int, char**);
int cmd_count(int, char**);

/* --- cmd_link.c --- */
int cmd_link(int, char**);
int cmd_hardlink(int, char**);
int cmd_ln(int, char**);
int cmd_symlink(int, char**);
int cmd_readlink(int, char**);

/* --- cmd_perm.c --- */
int cmd_chmod(int, char**);
int cmd_chown(int, char**);
int cmd_chgrp(int, char**);

/* --- cmd_util.c --- */
int cmd_uuid(int, char**);
int cmd_label(int, char**);
int cmd_blocks(int, char**);
int cmd_free(int, char**);
int cmd_used(int, char**);
int cmd_version(int, char**);
int cmd_truncate(int, char**);
int cmd_timestamp(int, char**);
int cmd_resize(int, char**);
int cmd_clri(int, char**);
int cmd_ncheck(int, char**);

/* superblock field readers */
int cmd_get_magic(int, char**);
int cmd_get_state(int, char**);
int cmd_get_blocks_total(int, char**);
int cmd_get_blocks_free(int, char**);
int cmd_get_blocks_used(int, char**);
int cmd_get_inodes_total(int, char**);
int cmd_get_inodes_free(int, char**);
int cmd_get_inodes_used(int, char**);
int cmd_get_block_size(int, char**);
int cmd_get_inode_size(int, char**);
int cmd_get_volume(int, char**);
int cmd_get_mount_count(int, char**);
int cmd_get_root_inode(int, char**);
int cmd_get_inode_bmp(int, char**);
int cmd_get_block_bmp(int, char**);
int cmd_get_inode_table(int, char**);
int cmd_get_uuid(int, char**);
int cmd_set_state(int, char**);
int cmd_set_volume(int, char**);
int cmd_set_label(int, char**);

/* aliases for old command names */
int cmd_magic(int, char**);
int cmd_state(int, char**);
int cmd_mount_count(int, char**);
int cmd_root_inode(int, char**);
int cmd_total_blocks(int, char**);
int cmd_free_blocks(int, char**);
int cmd_used_blocks(int, char**);
int cmd_total_inodes(int, char**);
int cmd_free_inodes(int, char**);
int cmd_used_inodes(int, char**);
int cmd_block_size(int, char**);
int cmd_inode_size(int, char**);
int cmd_uuid_dump(int, char**);
int cmd_volume_name(int, char**);

/* fs-prefixed aliases */
int cmd_fsnew(int, char**);
int cmd_fsls(int, char**);
int cmd_fscat(int, char**);
int cmd_fsfind(int, char**);
int cmd_fscp(int, char**);

/* tfs-prefixed aliases */
int cmd_tfs_format(int, char**);
int cmd_tfs_mkfs(int, char**);
int cmd_tfs_info(int, char**);
int cmd_tfs_ls(int, char**);
int cmd_tfs_cat(int, char**);
int cmd_tfs_mkdir(int, char**);
int cmd_tfs_rm(int, char**);
int cmd_tfs_cp(int, char**);
int cmd_tfs_mv(int, char**);
int cmd_tfs_link(int, char**);
int cmd_tfs_stat(int, char**);
int cmd_tfs_fsck(int, char**);
int cmd_tfs_chmod(int, char**);
int cmd_tfs_chown(int, char**);
int cmd_tfs_chgrp(int, char**);
int cmd_tfs_hexdump(int, char**);
int cmd_tfs_df(int, char**);
int cmd_tfs_du(int, char**);
int cmd_tfs_symlink(int, char**);
int cmd_tfs_readlink(int, char**);
int cmd_tfs_touch(int, char**);
int cmd_tfs_tree(int, char**);
int cmd_tfs_find(int, char**);
int cmd_tfs_grep(int, char**);
int cmd_tfs_verify(int, char**);
int cmd_tfs_label(int, char**);
int cmd_tfs_uuid(int, char**);
int cmd_tfs_resize(int, char**);
int cmd_tfs_truncate(int, char**);
int cmd_tfs_clri(int, char**);
int cmd_tfs_ncheck(int, char**);
int cmd_tfs_timestamp(int, char**);
int cmd_tfs_import(int, char**);
int cmd_tfs_export(int, char**);
int cmd_tfs_count(int, char**);
int cmd_tfs_walk(int, char**);
int cmd_tfs_cmp(int, char**);

/* --- cmd_debug.c --- */
int cmd_superblock(int, char**);
int cmd_bmpshow(int, char**);
int cmd_blockdump(int, char**);
int cmd_inodedump(int, char**);
int cmd_dentdump(int, char**);
int cmd_dirblocks(int, char**);
int cmd_bitmapstats(int, char**);
int cmd_walkblocks(int, char**);
int cmd_dump(int, char**);
int cmd_dumpblocks(int, char**);
int cmd_fragment(int, char**);
int cmd_sbpatch(int, char**);

/* legacy debug aliases */
int cmd_dump_super(int, char**);
int cmd_dump_inode(int, char**);
int cmd_block_dump(int, char**);
int cmd_show_bitmap(int, char**);

/* --- cmd_maintain.c --- */
int cmd_recover(int, char**);
int cmd_lost(int, char**);
int cmd_defrag(int, char**);
int cmd_sync(int, char**);
int cmd_clone(int, char**);
int cmd_scrub(int, char**);
int cmd_zero(int, char**);
int cmd_fill(int, char**);
int cmd_random(int, char**);
int cmd_journal(int, char**);
int cmd_snapshot(int, char**);

/* legacy maintain aliases */
int cmd_undelete(int, char**);
int cmd_backup_super(int, char**);
int cmd_restore_super(int, char**);
int cmd_dd(int, char**);
int cmd_tune(int, char**);
int cmd_zero_free(int, char**);
int cmd_lost_found(int, char**);

/* constant getters and converters */
int cmd_max_name(int, char**);
int cmd_max_volume(int, char**);
int cmd_max_inodes(int, char**);
int cmd_sb_block(int, char**);
int cmd_inode_bmp_block(int, char**);
int cmd_block_bmp_block(int, char**);
int cmd_inode_table_block(int, char**);
int cmd_data_start_block(int, char**);
int cmd_direct_pointers(int, char**);
int cmd_inline_max(int, char**);
int cmd_block2sector(int, char**);
int cmd_sector2block(int, char**);
int cmd_bytes2blocks(int, char**);
int cmd_blocks2bytes(int, char**);
int cmd_inode2block(int, char**);
int cmd_block2inode(int, char**);

/* file metadata */
int cmd_perms_dump(int, char**);
int cmd_timestamp_dump(int, char**);
int cmd_link_count(int, char**);
int cmd_is_dir(int, char**);
int cmd_is_file(int, char**);
int cmd_is_symlink(int, char**);
int cmd_file_size(int, char**);
int cmd_file_blocks(int, char**);
int cmd_file_type(int, char**);

int cmd_help(int, char**);

#endif
