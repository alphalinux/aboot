/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Disk boot configuration, originally in disk.c.
 * Copyright (C) 1996 Linus Torvalds, David Mosberger, and Michael Schwingen.
 */
#ifdef TESTING
#include <stdio.h>
#include <stdlib.h>
#else
#include "utils.h"
#endif
#include <string.h>
#include "bootfs.h"
#include "bootconf.h"
#include "config.h"

static int open_config(const struct bootfs *fs)
{
	static const char *const paths[] = {
		CONFIG_FILE, "/aboot.conf", "/etc/aboot.cfg", "/aboot.cfg"
	};
	unsigned int i;

	for (i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
		int fd = fs->open(paths[i]);

		if (fd >= 0)
			return fd;
	}
	return CONF_MISSING;
}

/* The firmware allocator has no working free(). Reuse the read buffer
 * across requests. Keep the line state across filesystem block boundaries.
 * A NULL output requests a listing, including comments.
 */
static int scan(const struct bootfs *fs, int key, char *out, size_t size)
{
	static char *block;
	static int allocated;
	int fd, bytes, i, rc = -1;
	long blk = 0;
	size_t used = 0;
	enum { START, COLON, TEXT, SKIP } state = START;

	if (fs->blocksize <= 0)
		return -1;
	if (fs->blocksize > allocated) {
		char *buf = malloc(fs->blocksize);

		if (!buf)
			return -1;
		block = buf;
		allocated = fs->blocksize;
	}
	fd = open_config(fs);
	if (fd < 0)
		return fd;
	for (;;) {
		bytes = fs->bread(fd, blk++, 1, block);
		if (bytes < 0 || bytes > fs->blocksize)
			goto done;
		if (!bytes)
			break;
		if (!out) {
			/* Keep each printf within the console's scratch buffer. */
			for (i = 0; i < bytes; ) {
				int n = bytes - i > 128 ? 128 : bytes - i;

				printf("%.*s", n, block + i);
				if (strnlen(block + i, n) < (size_t)n)
					goto end;
				i += n;
			}
			continue;
		}
		for (i = 0; i < bytes; i++) {
			char c = block[i];

			if (!c)
				goto end;
			if (c == '\n') {
				if (state == TEXT)
					goto end;
				state = START;
			} else if (state == START) {
				if (c == '-')
					goto end;
				if (c != ' ' && c != '\t' && c != '\r')
					state = c == key ? COLON : SKIP;
			} else if (state == COLON) {
				state = c == ':' ? TEXT : SKIP;
			} else if (state == TEXT) {
				if (c == '#' && (!used || out[used - 1] == ' '))
					goto end;
				if (c == '\r')
					continue;
				if (c == '\t')
					c = ' ';
				if (!used && c == ' ')
					continue;
				if (used + 1 >= size)
					goto done;
				out[used++] = c;
			}
		}
	}
end:
	if (!out) {
		rc = 0;
	} else if (state == TEXT && used) {
		while (used && out[used - 1] == ' ')
			used--;
		out[used] = 0;
		if (used)
			rc = 0;
	}
done:
	fs->close(fd);
	return rc;
}

int list_presets(const struct bootfs *fs)
{
	return scan(fs, 0, NULL, 0);
}

int read_preset(const struct bootfs *fs, int key, char *out, size_t size,
		const char *extra)
{
	int rc;

	if (!size || !out)
		return -1;
	rc = scan(fs, key, out, size);
	if (!rc && extra && *extra) {
		size_t len = strlen(out);

		if (strlen(extra) + 1 >= size - len) {
			rc = -1;
		} else {
			out[len++] = ' ';
			strcpy(out + len, extra);
		}
	}
	if (rc)
		out[0] = 0;
	return rc;
}
