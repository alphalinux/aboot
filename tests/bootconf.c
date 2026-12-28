/* SPDX-License-Identifier: GPL-2.0-or-later */
/* cc -DTESTING -Iinclude bootconf.c tests/bootconf.c -o /tmp/test-conf */
#include <assert.h>
#include <string.h>
#include "bootfs.h"
#include "bootconf.h"

static const char *data, *path;
static int opened, fail = -1;

static int find(const char *name)
{
	if (strcmp(name, path))
		return -1;
	assert(!opened);
	opened = 1;
	return 0;
}

static int read_block(int fd, long block, long count, char *out)
{
	size_t i = block * 7;
	int n = 0;

	assert(opened && fd == 0 && count == 1);
	if (block == fail)
		return -1;
	while (n < 7 && i < strlen(data))
		out[n++] = data[i++];
	return n;
}

static void finish(int fd)
{
	assert(opened && fd == 0);
	opened = 0;
}

int main(void)
{
	struct bootfs fs = { .open = find, .bread = read_block, .close = finish,
			     .blocksize = 7 };
	char buf[32];

	path = "/etc/aboot.conf";
	data = "# notes\n 0: 1/boot/linux ro\t# default\r\n1:2/old\n-\n2:bad\n";
	assert(!list_presets(&fs));
	assert(!read_preset(&fs, '0', buf, sizeof(buf), "quiet"));
	assert(!strcmp(buf, "1/boot/linux ro quiet"));
	assert(!read_preset(&fs, '1', buf, 6, NULL));
	assert(!strcmp(buf, "2/old"));
	assert(read_preset(&fs, '1', buf, 5, NULL) < 0 && !*buf);
	assert(read_preset(&fs, '1', buf, 7, "x") < 0 && !*buf);
	assert(read_preset(&fs, '2', buf, sizeof(buf), NULL) < 0 && !*buf);
	path = "/aboot.cfg";
	data = "4bad\n4:kernel";
	assert(!read_preset(&fs, '4', buf, sizeof(buf), NULL));
	assert(!strcmp(buf, "kernel"));
	fail = 1;
	assert(read_preset(&fs, '4', buf, sizeof(buf), NULL) < 0 && !*buf);
	assert(list_presets(&fs) < 0);
	path = "";
	assert(list_presets(&fs) == CONF_MISSING && !opened);
	return 0;
}
