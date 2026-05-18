# tfs-tools

**162 commands** for managing **tFS** (tOS Filesystem) images from Linux.

tFS is a custom filesystem designed for the tOS hobby OS, featuring bitmap allocation, inode-based metadata, and a simple on-disk layout. These tools let you create, inspect, modify, and debug tFS images without booting tOS.

## Features

- Create, format, and resize tFS images
- Full directory and file operations (ls, mkdir, cp, mv, rm, cat, etc.)
- Hard links, symbolic links, permissions, ownership
- Import/export files between host and tFS image
- Debug tools: hex dump, inode dump, dentry dump, block walk, bitmap inspect
- Maintenance: fsck, scrub, defrag, recover, zero-free, clone, snapshot
- Superblock field readers: magic, state, blocks, inodes, UUID, volume label
- Converter utilities: block-to-sector, bytes-to-blocks, inode-to-block
- File metadata queries: size, type, link count, permissions, timestamps

## Building

Requires GCC and standard POSIX libraries.

```sh
git clone <repo-url> tfs-tools
cd tfs-tools
make
```

Produces a **statically linked** `tfs-tools` binary.

Dependencies: `lib/libtfs.a`, `include/tfs.h` (vendored in-tree).

## Usage

```sh
./tfs-tools <command> [args...]
./tfs-tools help          # list all commands
./tfs-tools format <img> <blocks> [label]   # create a filesystem
./tfs-tools ls <img> <path>
./tfs-tools mkdir <img> <path>
```

Most commands take the image path as the first argument and a tFS path as the second.

## Command Categories

### Core
| Command | Action |
|---------|--------|
| `format` / `mkfs` | Create a tFS filesystem |
| `info` | Show filesystem summary |
| `stat` | Show inode/file details |
| `verify` / `fsck` | Check and repair integrity |
| `checksum` | Compute filesystem checksum |

### Listing & Navigation
| Command | Action |
|---------|--------|
| `ls` | List directory contents |
| `tree` | Display directory tree |
| `walk` | Walk directory tree recursively |
| `find` | Find files by name |
| `grep` | Search file contents |
| `du` | Show directory usage |
| `df` | Show free space |
| `count` | Count files and directories |

### File Operations
| Command | Action |
|---------|--------|
| `cat` | Print file contents |
| `head` | Print first N bytes |
| `tail` | Print last N bytes |
| `hexdump` | Hex dump of file |
| `cmp` | Compare two files |
| `cp` | Copy files host <-> tFS |
| `import` | Import from host |
| `export` | Export to host |
| `mv` | Move/rename file |
| `rm` | Remove file |
| `touch` | Create empty file |
| `mkdir` | Create directory |
| `rmdir` | Remove empty directory |

### Permissions
| Command | Action |
|---------|--------|
| `chmod` | Change permissions |
| `chown` | Change owner |
| `chgrp` | Change group |

### Links
| Command | Action |
|---------|--------|
| `ln` / `hardlink` | Create hard link |
| `symlink` | Create symbolic link |
| `readlink` | Read symbolic link |

### Volume Metadata
| Command | Action |
|---------|--------|
| `label` | Get/set volume label |
| `uuid` | Print filesystem UUID |
| `version` | Print tool version |
| `blocks` / `free` / `used` | Block counts |
| `truncate` | Truncate a file |
| `timestamp` | Show file timestamps |
| `resize` | Resize filesystem |
| `clri` | Clear inode |
| `ncheck` | List inode numbers |

### Debug
| Command | Action |
|---------|--------|
| `superblock` | Print superblock info |
| `bmpshow` | Show bitmap contents |
| `blockdump` | Dump raw block hex |
| `inodedump` | Dump inode structure |
| `dentdump` | Dump directory entries |
| `dirblocks` | Dump directory block map |
| `bitmapstats` | Show bitmap statistics |
| `walkblocks` | Walk file block list |
| `fragment` | Check file fragmentation |
| `sbpatch` | Patch superblock field |

### Maintenance
| Command | Action |
|---------|--------|
| `recover` / `lost` | Recover deleted files |
| `defrag` | Defragment files |
| `sync` | Sync superblock to disk |
| `clone` / `snapshot` | Clone filesystem image |
| `scrub` | Check all blocks |
| `zero` | Zero entire image |
| `fill` | Fill with byte value |
| `random` | Fill with random data |
| `journal` | Journal status |

### Legacy Aliases
`dump-super`, `dump-inode`, `block-dump`, `show-bitmap`, `undelete`, `backup-super`, `restore-super`, `dd`, `tune`, `zero-free`, `lost-found`

### Prefix Aliases
`fs-` prefix: `fsnew`, `fsls`, `fscat`, `fsfind`, `fscp`

`tfs-` prefix: `tfs-format`, `tfs-mkfs`, `tfs-info`, `tfs-ls`, `tfs-cat`, `tfs-mkdir`, `tfs-rm`, `tfs-cp`, `tfs-mv`, `tfs-link`, `tfs-stat`, `tfs-fsck`, `tfs-chmod`, `tfs-chown`, `tfs-chgrp`, `tfs-hexdump`, `tfs-df`, `tfs-du`, `tfs-symlink`, `tfs-readlink`, `tfs-touch`, `tfs-tree`, `tfs-find`, `tfs-grep`, `tfs-verify`, `tfs-label`, `tfs-uuid`, `tfs-resize`, `tfs-truncate`, `tfs-clri`, `tfs-ncheck`, `tfs-timestamp`, `tfs-import`, `tfs-export`, `tfs-count`, `tfs-walk`, `tfs-cmp`

### Superblock Field Readers & File Metadata

Short commands for quick queries:

`magic`, `state`, `mount-count`, `root-inode`, `total-blocks`, `free-blocks`, `used-blocks`, `total-inodes`, `free-inodes`, `used-inodes`, `block-size`, `inode-size`, `max-name`, `max-volume`, `max-inodes`, `sb-block`, `inode-bmp-block`, `block-bmp-block`, `inode-table-block`, `data-start-block`, `direct-pointers`, `inline-max`, `uuid-dump`, `volume-name`

File metadata: `file-size`, `file-blocks`, `file-type`, `is-dir`, `is-file`, `is-symlink`, `link-count`, `perms-dump`, `timestamp-dump`

Converters: `block2sector`, `sector2block`, `bytes2blocks`, `blocks2bytes`, `inode2block`, `block2inode`

## Examples

```sh
# Create a 32 MB filesystem
./tfs-tools format test.img 8192 MyVolume

# Show info
./tfs-tools info test.img

# Create directories and files
./tfs-tools mkdir test.img /docs
./tfs-tools touch test.img /readme.txt
./tfs-tools ls test.img /

# Import and export files
echo "hello" > host.txt
./tfs-tools import test.img host.txt /imported.txt
./tfs-tools cat test.img /imported.txt
./tfs-tools export test.img /imported.txt exported.txt

# Links
./tfs-tools ln test.img /readme.txt /link-to-readme
./tfs-tools symlink test.img /docs /docs-symlink

# Debug
./tfs-tools superblock test.img
./tfs-tools dentdump test.img /
./tfs-tools blockdump test.img 4100
```

## tFS On-Disk Layout

| Block Range | Content |
|-------------|---------|
| 0 | Reserved (boot block) |
| 1 | Superblock |
| 2 | Inode bitmap |
| 3 ... 3+N | Block bitmap |
| 4 ... 4+M | Inode table (65536 inodes, 16 per block) |
| > 4+M | Data blocks |

- Block size: 4096 bytes
- Inode size: 256 bytes
- Max inodes: 65536
- Max filename length: 255 bytes
- 12 direct + 1 indirect + 1 double-indirect block pointers per inode

## License

GNU Affero General Public License v3.0. See [LICENSE](LICENSE).
