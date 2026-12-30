#ifndef _SELINUX_HIRA_MASK_H
#define _SELINUX_HIRA_MASK_H

#include <linux/cred.h>
#include <linux/slab.h>
#include <linux/string.h>

#ifdef CONFIG_KSU_SUSFS_SELINUX_MASK

/* Only mask SELinux policy queries coming from ordinary app UIDs.
 * Root, system_server and KernelSU manager keep the real policy view.
 */
static inline bool hira_mask_should_hide(void)
{
	return current_uid().val >= 10000;
}

static inline bool hira_is_hidden_ctx(const char *s)
{
	if (!s)
		return false;
	return !strncmp(s, "u:r:ksu:", 8) ||
	       !strncmp(s, "u:r:su:", 7) ||
	       !strncmp(s, "u:r:su_system:", 14) ||
	       strstr(s, "ksu_file") ||
	       strstr(s, "xposed_data") ||
	       strstr(s, "xposed_file") ||
	       strstr(s, "zygisk_file");
}

static inline char *hira_mask_context(const char *s, gfp_t gfp)
{
	if (!strncmp(s, "u:r:", 4))
		return kasprintf(gfp, "u:r:untrusted_app:s0");
	return kasprintf(gfp, "u:object_r:system_data_file:s0");
}

#else

static inline bool hira_mask_should_hide(void) { return false; }
static inline bool hira_is_hidden_ctx(const char *s) { return false; }
static inline char *hira_mask_context(const char *s, gfp_t gfp) { return NULL; }

#endif
#endif
