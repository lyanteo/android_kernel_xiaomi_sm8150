#ifndef _SELINUX_HIRA_MASK_H
#define _SELINUX_HIRA_MASK_H

#include <linux/kernel.h>
#include <linux/cred.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "../../KernelSU-Next/kernel/manager/manager_identity.h"
extern bool __ksu_is_allow_uid_for_current(uid_t uid);

#ifdef CONFIG_KSU_SUSFS_SELINUX_MASK

/* Only mask SELinux policy queries coming from ordinary app UIDs.
 * Root, system_server, KernelSU manager and root-granted apps keep
 * the real policy view so su escalation and module installation work.
 */
static inline bool hira_mask_should_hide(void)
{
	uid_t uid = current_uid().val;

	if (uid < 10000)
		return false;
	if (is_uid_manager(uid))
		return false;
	if (__ksu_is_allow_uid_for_current(uid))
		return false;
	return true;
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

/* Turn a mutable hidden context into an equally long invalid context so the
 * normal policy validation path runs and fails at the same point as an invalid
 * context. This avoids a timing side channel from an early EINVAL.
 */
static inline void hira_mutate_hidden_ctx(char *s)
{
	static const char *const tokens[] = {
		"u:r:ksu:", "u:r:su:", "u:r:su_system:",
		"ksu_file", "xposed_data", "xposed_file", "zygisk_file"
	};
	unsigned int i, n;
	char *p, *end;

	if (!s)
		return;
	n = strlen(s);
	for (i = 0; i < ARRAY_SIZE(tokens); i++) {
		p = strstr(s, tokens[i]);
		if (!p)
			continue;
		end = p + strlen(tokens[i]);
		while (*end == ':')
			end++;
		if (end - s + 1 >= n + 2)
			return;
		memmove(end + 1, end, strlen(end) + 1);
		*end = 'X';
		return;
	}
}

#else

static inline bool hira_mask_should_hide(void) { return false; }
static inline bool hira_is_hidden_ctx(const char *s) { return false; }
static inline char *hira_mask_context(const char *s, gfp_t gfp) { return NULL; }
static inline void hira_mutate_hidden_ctx(char *s) { }

#endif
#endif
