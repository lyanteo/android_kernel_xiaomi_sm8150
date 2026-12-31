#!/system/bin/sh
# HiraTeam SUSFS v1.5.5 rules for POCO X3 Pro (vayu), Android 10
# Hides root/manager paths and mounts from non-root zygote-spawned user apps.
PATH=/data/adb/ksu/bin:$PATH
SUSFS_BIN=/data/adb/ksu/bin/ksu_susfs

[ -x "$SUSFS_BIN" ] || exit 0

# IMPORTANT: never add_sus_path on KSU manager, HMA-OSS or LSPosed Manager's
# own /data/data and /data/app directories. SUSFS hides them from their own
# non-root process too, which breaks root management and HMA concealment.

# 1. Hide root working dirs and tool app data dirs (inode based).
#    Must run after KSU module mounts have settled. Do not add /sdcard subpaths.
for p in \
  /data/adb \
  /data/adb/ksu \
  /data/adb/modules \
  /debug_ramdisk \
  /data/data/moe.shizuku.privileged.api \
  /data/data/com.termux \
  /data/data/bin.mt.plus.canary \
  /data/data/bin.mt.termex \
  /data/user/0/moe.shizuku.privileged.api; do
  [ -e "$p" ] && "$SUSFS_BIN" add_sus_path "$p" >/dev/null 2>&1
done

# 1b. Hide installed APK directories (/data/app/...) of tool packages.
#     HMA handles PackageManager; this closes direct file-path enumeration.
for pkg in \
  moe.shizuku.privileged.api \
  com.termux \
  bin.mt.plus.canary \
  bin.mt.termex; do
  for d in /data/app/*/"${pkg}"-* /data/app/"${pkg}"-*; do
    [ -d "$d" ] && "$SUSFS_BIN" add_sus_path "$d" >/dev/null 2>&1
  done
done

# 2. Hide KSU and LSPosed mount entries from /proc/self/[mounts|mountinfo|mountstat].
#    Kernel auto-add options also cover default KSU and bind mounts.
for p in \
  /data/adb/modules \
  /debug_ramdisk \
  /data/adb/ksu \
  /system/etc/hosts \
  /data/adb/modules/zygisk_lsposed \
  /system/apex/com.android.art/bin/dex2oat \
  /apex/com.android.art/bin/dex2oat; do
  [ -e "$p" ] && "$SUSFS_BIN" add_sus_mount "$p" >/dev/null 2>&1
done

# 3. Hide loopback ext4/jbd2 nodes exposed by module images.
for d in /proc/fs/jbd2/loop* /proc/fs/ext4/loop*; do
  [ -e "$d" ] && "$SUSFS_BIN" add_sus_path "$d" >/dev/null 2>&1
done

# 4. Optional: spoof uname to exact stock ROM values.
#    "$SUSFS_BIN" set_uname '<stock release>' '<stock version>' >/dev/null 2>&1

exit 0
