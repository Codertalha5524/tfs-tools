CC = gcc
CFLAGS = -Wall -Wextra -I include -O2
LDFLAGS = -L lib
LDLIBS = -ltfs

SRCS = src/main.c src/helpers.c src/cmd_core.c src/cmd_file.c src/cmd_dir.c \
       src/cmd_link.c src/cmd_perm.c src/cmd_util.c src/cmd_debug.c src/cmd_maintain.c
OBJS = $(SRCS:.c=.o)

TARGET = tfs-tools

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS) lib/libtfs.a
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS) $(LDLIBS) -static

%.o: %.c include/tfs_tools.h include/tfs.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)
