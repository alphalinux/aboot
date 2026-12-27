/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ABOOT_BOOTCONF_H
#define ABOOT_BOOTCONF_H

#include <stddef.h>

struct bootfs;

#define CONF_MISSING (-2)

/* Return 0 on success, CONF_MISSING when no configuration file exists,
 * or -1 on a read error, invalid entry or unknown preset.
 */
int list_presets(const struct bootfs *fs);
int read_preset(const struct bootfs *fs, int key, char *out, size_t size,
		const char *extra);

#endif
