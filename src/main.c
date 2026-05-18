#include "tfs_tools.h"

cmd_t commands[] = {
    /* Core */
    { "format",         cmd_format,       "Format a tFS image" },
    { "mkfs",           cmd_mkfs,         "Format (alias)" },
    { "info",           cmd_info,         "Show filesystem information" },
    { "stat",           cmd_stat,         "Show inode/file details" },
    { "verify",         cmd_verify,       "Verify filesystem integrity" },
    { "fsck",           cmd_fsck,         "Check and repair filesystem" },
    { "checksum",       cmd_checksum,     "Compute filesystem checksum" },

    /* Listing */
    { "ls",             cmd_ls,           "List directory contents" },
    { "tree",           cmd_tree,         "Display directory tree" },
    { "walk",           cmd_walk,         "Walk directory tree" },
    { "find",           cmd_find,         "Find files by name" },
    { "grep",           cmd_grep,         "Search file contents" },
    { "du",             cmd_du,           "Show directory usage" },
    { "df",             cmd_df,           "Show free space" },
    { "count",          cmd_count,        "Count files and dirs" },

    /* File operations */
    { "cat",            cmd_cat,          "Print file contents" },
    { "head",           cmd_head,         "Print first N bytes" },
    { "tail",           cmd_tail,         "Print last N bytes" },
    { "hexdump",        cmd_hexdump,      "Hex dump of file" },
    { "cmp",            cmd_cmp,          "Compare two files" },
    { "cp",             cmd_cp,           "Copy files host<->tFS" },
    { "import",         cmd_import,       "Import from host" },
    { "export",         cmd_export,       "Export to host" },
    { "mv",             cmd_mv,           "Move/rename file" },
    { "rm",             cmd_rm,           "Remove file" },
    { "touch",          cmd_touch,        "Create empty file" },
    { "mkdir",          cmd_mkdir,        "Create directory" },
    { "rmdir",          cmd_rmdir,        "Remove empty directory" },
    { "chmod",          cmd_chmod,        "Change permissions" },
    { "chown",          cmd_chown,        "Change owner" },
    { "chgrp",          cmd_chgrp,        "Change group" },

    /* Links */
    { "ln",             cmd_ln,           "Create hard link" },
    { "symlink",        cmd_symlink,      "Create symbolic link" },
    { "readlink",       cmd_readlink,     "Read symbolic link" },
    { "hardlink",       cmd_hardlink,     "Create hard link (alias)" },

    /* Volume metadata */
    { "label",          cmd_label,        "Get/set volume label" },
    { "uuid",           cmd_uuid,         "Print filesystem UUID" },
    { "version",        cmd_version,      "Print tool version" },
    { "blocks",         cmd_blocks,       "Print total block count" },
    { "free",           cmd_free,         "Print free block count" },
    { "used",           cmd_used,         "Print used block count" },
    { "truncate",       cmd_truncate,     "Truncate a file" },
    { "timestamp",      cmd_timestamp,    "Show file timestamps" },
    { "resize",         cmd_resize,       "Resize filesystem" },
    { "clri",           cmd_clri,         "Clear inode" },
    { "ncheck",         cmd_ncheck,       "List inode numbers" },

    /* Debug */
    { "superblock",     cmd_superblock,   "Print superblock info" },
    { "bmpshow",        cmd_bmpshow,      "Show bitmap contents" },
    { "blockdump",      cmd_blockdump,    "Dump raw block hex" },
    { "inodedump",      cmd_inodedump,    "Dump inode structure" },
    { "dentdump",       cmd_dentdump,     "Dump directory entries" },
    { "dirblocks",      cmd_dirblocks,    "Dump directory block map" },
    { "bitmapstats",    cmd_bitmapstats,  "Show bitmap statistics" },
    { "walkblocks",     cmd_walkblocks,   "Walk file block list" },
    { "dump",           cmd_dump,         "Dump file hex (alias)" },
    { "dumpblocks",     cmd_dumpblocks,   "Dump raw block (alias)" },
    { "fragment",       cmd_fragment,     "Check file fragmentation" },
    { "sbpatch",        cmd_sbpatch,      "Patch superblock field" },

    /* Maintenance */
    { "recover",        cmd_recover,      "Recover deleted files" },
    { "lost",           cmd_lost,         "Recover (alias)" },
    { "defrag",         cmd_defrag,       "Defragment files" },
    { "sync",           cmd_sync,         "Sync superblock to disk" },
    { "clone",          cmd_clone,        "Clone filesystem image" },
    { "scrub",          cmd_scrub,        "Check all blocks" },
    { "zero",           cmd_zero,         "Zero entire image" },
    { "fill",           cmd_fill,         "Fill with byte value" },
    { "random",         cmd_random,       "Fill with random data" },
    { "journal",        cmd_journal,      "Journal status" },
    { "snapshot",       cmd_snapshot,     "Snapshot (alias for clone)" },

    /* Legacy debug aliases */
    { "dump-super",     cmd_dump_super,   "Dump superblock (legacy)" },
    { "dump-inode",     cmd_dump_inode,   "Dump inode (legacy)" },
    { "block-dump",     cmd_block_dump,   "Dump block (legacy)" },
    { "show-bitmap",    cmd_show_bitmap,  "Show bitmap (legacy)" },

    /* Legacy maintain aliases */
    { "undelete",       cmd_undelete,     "Undelete (alias)" },
    { "backup-super",   cmd_backup_super, "Backup superblock" },
    { "restore-super",  cmd_restore_super,"Restore superblock" },
    { "dd",             cmd_dd,           "Raw block copy" },
    { "tune",           cmd_tune,         "Tune parameters" },
    { "zero-free",      cmd_zero_free,    "Zero free blocks" },
    { "lost-found",     cmd_lost_found,   "Create lost+found" },

    /* fs- prefixed aliases */
    { "fsnew",          cmd_fsnew,        "Format (alias)" },
    { "fsls",           cmd_fsls,         "List (alias)" },
    { "fscat",          cmd_fscat,        "Cat (alias)" },
    { "fsfind",         cmd_fsfind,       "Find (alias)" },
    { "fscp",           cmd_fscp,         "Copy (alias)" },

    /* tfs- prefixed aliases */
    { "tfs-format",     cmd_tfs_format,   "Format (tfs prefix)" },
    { "tfs-mkfs",       cmd_tfs_mkfs,     "Mkfs (tfs prefix)" },
    { "tfs-info",       cmd_tfs_info,     "Info (tfs prefix)" },
    { "tfs-ls",         cmd_tfs_ls,       "List (tfs prefix)" },
    { "tfs-cat",        cmd_tfs_cat,      "Cat (tfs prefix)" },
    { "tfs-mkdir",      cmd_tfs_mkdir,    "Mkdir (tfs prefix)" },
    { "tfs-rm",         cmd_tfs_rm,       "Remove (tfs prefix)" },
    { "tfs-cp",         cmd_tfs_cp,       "Copy (tfs prefix)" },
    { "tfs-mv",         cmd_tfs_mv,       "Move (tfs prefix)" },
    { "tfs-link",       cmd_tfs_link,     "Link (tfs prefix)" },
    { "tfs-stat",       cmd_tfs_stat,     "Stat (tfs prefix)" },
    { "tfs-fsck",       cmd_tfs_fsck,     "Fsck (tfs prefix)" },
    { "tfs-chmod",      cmd_tfs_chmod,    "Chmod (tfs prefix)" },
    { "tfs-chown",      cmd_tfs_chown,    "Chown (tfs prefix)" },
    { "tfs-chgrp",      cmd_tfs_chgrp,    "Chgrp (tfs prefix)" },
    { "tfs-hexdump",    cmd_tfs_hexdump,  "Hexdump (tfs prefix)" },
    { "tfs-df",         cmd_tfs_df,       "Df (tfs prefix)" },
    { "tfs-du",         cmd_tfs_du,       "Du (tfs prefix)" },
    { "tfs-symlink",    cmd_tfs_symlink,  "Symlink (tfs prefix)" },
    { "tfs-readlink",   cmd_tfs_readlink, "Readlink (tfs prefix)" },
    { "tfs-touch",      cmd_tfs_touch,    "Touch (tfs prefix)" },
    { "tfs-tree",       cmd_tfs_tree,     "Tree (tfs prefix)" },
    { "tfs-find",       cmd_tfs_find,     "Find (tfs prefix)" },
    { "tfs-grep",       cmd_tfs_grep,     "Grep (tfs prefix)" },
    { "tfs-verify",     cmd_tfs_verify,   "Verify (tfs prefix)" },
    { "tfs-label",      cmd_tfs_label,    "Label (tfs prefix)" },
    { "tfs-uuid",       cmd_tfs_uuid,     "UUID (tfs prefix)" },
    { "tfs-resize",     cmd_tfs_resize,   "Resize (tfs prefix)" },
    { "tfs-truncate",   cmd_tfs_truncate, "Truncate (tfs prefix)" },
    { "tfs-clri",       cmd_tfs_clri,     "Clri (tfs prefix)" },
    { "tfs-ncheck",     cmd_tfs_ncheck,   "Ncheck (tfs prefix)" },
    { "tfs-timestamp",  cmd_tfs_timestamp,"Timestamp (tfs prefix)" },
    { "tfs-import",     cmd_tfs_import,   "Import (tfs prefix)" },
    { "tfs-export",     cmd_tfs_export,   "Export (tfs prefix)" },
    { "tfs-count",      cmd_tfs_count,    "Count (tfs prefix)" },
    { "tfs-walk",       cmd_tfs_walk,     "Walk (tfs prefix)" },
    { "tfs-cmp",        cmd_tfs_cmp,      "Cmp (tfs prefix)" },

    /* Superblock field readers (short commands) */
    { "magic",          cmd_magic,        "Print superblock magic" },
    { "state",          cmd_state,        "Print filesystem state" },
    { "mount-count",    cmd_mount_count,  "Print mount count" },
    { "root-inode",     cmd_root_inode,   "Print root inode" },
    { "total-blocks",   cmd_total_blocks, "Print total blocks" },
    { "free-blocks",    cmd_free_blocks,  "Print free blocks" },
    { "used-blocks",    cmd_used_blocks,  "Print used blocks" },
    { "total-inodes",   cmd_total_inodes, "Print total inodes" },
    { "free-inodes",    cmd_free_inodes,  "Print free inodes" },
    { "used-inodes",    cmd_used_inodes,  "Print used inodes" },
    { "block-size",     cmd_block_size,   "Print block size" },
    { "inode-size",     cmd_inode_size,   "Print inode size" },
    { "max-name",       cmd_max_name,     "Print max name length" },
    { "max-volume",     cmd_max_volume,   "Print max volume name" },
    { "max-inodes",     cmd_max_inodes,   "Print max inode count" },
    { "sb-block",       cmd_sb_block,     "Print superblock block" },
    { "inode-bmp-block",cmd_inode_bmp_block,"Print inode bitmap block" },
    { "block-bmp-block",cmd_block_bmp_block,"Print block bitmap block" },
    { "inode-table-block",cmd_inode_table_block,"Print inode table block" },
    { "data-start-block",cmd_data_start_block,"Print data start block" },
    { "direct-pointers",cmd_direct_pointers,"Print direct pointer count" },
    { "inline-max",     cmd_inline_max,   "Print inline max size" },
    { "uuid-dump",      cmd_uuid_dump,    "Print filesystem UUID" },
    { "volume-name",    cmd_volume_name,  "Print volume name" },

    /* Converters */
    { "block2sector",   cmd_block2sector, "Block number -> sector" },
    { "sector2block",   cmd_sector2block, "Sector number -> block" },
    { "bytes2blocks",   cmd_bytes2blocks, "Bytes -> blocks" },
    { "blocks2bytes",   cmd_blocks2bytes, "Blocks -> bytes" },
    { "inode2block",    cmd_inode2block,  "Inode -> block number" },
    { "block2inode",    cmd_block2inode,  "Block -> inode range" },

    /* File metadata */
    { "file-size",      cmd_file_size,    "Print file size" },
    { "file-blocks",    cmd_file_blocks,  "Print file blocks" },
    { "file-type",      cmd_file_type,    "Print file type" },
    { "is-dir",         cmd_is_dir,       "Check if directory" },
    { "is-file",        cmd_is_file,      "Check if regular file" },
    { "is-symlink",     cmd_is_symlink,   "Check if symlink" },
    { "link-count",     cmd_link_count,   "Print link count" },
    { "perms-dump",     cmd_perms_dump,   "Print permission bits" },
    { "timestamp-dump", cmd_timestamp_dump,"Print timestamps" },

    /* Help */
    { "help",           cmd_help,         "Show this help" },
    { 0, 0, 0 }
};

int num_cmds = 0;

int main(int argc, char **argv)
{
    for (int i = 0; commands[i].name; i++) num_cmds = i + 1;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
        fprintf(stderr, "Try '%s help' for a list of commands.\n", argv[0]);
        return 1;
    }

    const char *cmd = argv[1];
    for (int i = 0; commands[i].name; i++) {
        if (strcmp(cmd, commands[i].name) == 0)
            return commands[i].func(argc - 1, argv + 1);
    }

    fprintf(stderr, "Unknown command: %s\n", cmd);
    fprintf(stderr, "Try '%s help' for a list of commands.\n", argv[0]);
    return 1;
}

int cmd_help(int argc, char **argv)
{
    (void)argc; (void)argv;
    printf("tfs-tools - tFS Filesystem Utilities v0.8.1\n");
    printf("Usage: tfs-tools <command> [args...]\n\n");
    for (int i = 0; commands[i].name; i++) {
        const char *cat = "";
        if (i == 0) cat = "Core:\n";
        else if (!strcmp(commands[i].name, "ls")) cat = "\nListing:\n";
        else if (!strcmp(commands[i].name, "cat")) cat = "\nFile operations:\n";
        else if (!strcmp(commands[i].name, "ln")) cat = "\nLinks:\n";
        else if (!strcmp(commands[i].name, "label")) cat = "\nVolume metadata:\n";
        else if (!strcmp(commands[i].name, "superblock")) cat = "\nDebug:\n";
        else if (!strcmp(commands[i].name, "recover")) cat = "\nMaintenance:\n";
        else if (!strcmp(commands[i].name, "dump-super")) cat = "\nLegacy aliases:\n";
        else if (!strcmp(commands[i].name, "fsnew")) cat = "\nfs- prefixed:\n";
        else if (!strcmp(commands[i].name, "tfs-format")) cat = "\ntfs- prefixed:\n";
        else if (!strcmp(commands[i].name, "magic")) cat = "\nSuperblock field readers:\n";
        else if (!strcmp(commands[i].name, "block2sector")) cat = "\nConverters:\n";
        else if (!strcmp(commands[i].name, "file-size")) cat = "\nFile metadata:\n";
        if (*cat) printf("%s", cat);
        printf("  %-18s %s\n", commands[i].name, commands[i].help);
    }
    printf("\nTotal: %d commands\n", num_cmds);
    return 0;
}
