#!/system/bin/sh
PATH=/data/adb/ksu/bin:$PATH
SUSFS_BIN=/data/adb/ksu/bin/ksu_susfs

[ -x "$SUSFS_BIN" ] || exit 0

# Kernel log is disabled by default (CONFIG_KSU_SUSFS_ENABLE_LOG=n).
# Uncomment to turn it off explicitly if you enabled it at build time.
# "$SUSFS_BIN" enable_log 0 >/dev/null 2>&1

exit 0
