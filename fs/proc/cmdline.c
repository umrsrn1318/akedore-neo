// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>

#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
extern struct static_key_false susfs_is_fake_cmdline_or_bootconfig_buffer_set;
extern void susfs_spoof_cmdline_or_bootconfig(struct seq_file *m);
#endif

/*
 * An unlocked bootloader appends verifiedbootstate=orange, flash.locked=0 and
 * device_state=unlocked to /proc/cmdline, which app-shielding SDKs read as a
 * modified device. Present the stock locked/green string instead. Each token
 * keeps its length (space padded) so it is an in-place copy on a private
 * buffer; the real saved_command_line is untouched. First-stage init derives
 * ro.boot.* from /proc/cmdline, so those props read locked too.
 */
static void umr_sanitize_cmdline(char *s)
{
	static const struct { const char *from, *to; } reps[] = {
		{ "verifiedbootstate=orange", "verifiedbootstate=green " },
		{ "verifiedbootstate=yellow", "verifiedbootstate=green " },
		{ "flash.locked=0",           "flash.locked=1" },
		{ "device_state=unlocked",    "device_state=locked  " },
	};
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(reps); i++) {
		size_t fl = strlen(reps[i].from);
		char *p = s;

		/* reps[i].to is built to be exactly fl bytes long (space-padded) */
		while ((p = strstr(p, reps[i].from))) {
			memcpy(p, reps[i].to, fl);
			p += fl;
		}
	}
}

static int cmdline_proc_show(struct seq_file *m, void *v)
{
	char *buf;

#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	if (static_branch_likely(&susfs_is_fake_cmdline_or_bootconfig_buffer_set)) {
		susfs_spoof_cmdline_or_bootconfig(m);
		return 0;
	}
#endif
	buf = kstrdup(saved_command_line, GFP_KERNEL);
	if (buf) {
		umr_sanitize_cmdline(buf);
		seq_puts(m, buf);
		seq_putc(m, '\n');
		kfree(buf);
		return 0;
	}
	seq_puts(m, saved_command_line);
	seq_putc(m, '\n');
	return 0;
}

static int __init proc_cmdline_init(void)
{
	proc_create_single("cmdline", 0, NULL, cmdline_proc_show);
	return 0;
}
fs_initcall(proc_cmdline_init);
