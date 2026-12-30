#!/system/bin/sh
# HiraTeam SUSFS v1.5.5 rules for POCO X3 Pro (vayu), Android 10
# Hides root/manager paths and mounts from non-root zygote-spawned user apps.
PATH=/data/adb/ksu/bin:$PATH
SUSFS_BIN=/data/adb/ksu/bin/ksu_susfs

[ -x "$SUSFS_BIN" ] || exit 0

# 1. Hide root, manager, LSPosed, HMA and module paths (inode based).
#    Must run after KSU module mounts have settled. Do not add /sdcard subpaths.
for p in \
  /data/adb \
  /data/adb/ksu \
  /data/adb/modules \
  /debug_ramdisk \
  /data/data/com.rifsxd.ksunext \
  /data/data/org.lsposed.manager \
  /data/data/org.frknkrc44.hma_oss \
  /data/data/moe.shizuku.privileged.api \
  /data/data/com.termux \
  /data/data/bin.mt.plus.canary \
  /data/data/bin.mt.termex \
  /data/user/0/com.rifsxd.ksunext \
  /data/user/0/org.lsposed.manager \
  /data/user/0/org.frknkrc44.hma_oss \
  /data/user/0/moe.shizuku.privileged.api; do
  [ -e "$p" ] && "$SUSFS_BIN" add_sus_path "$p" >/dev/null 2>&1
done

# 1b. Hide installed APK directories (/data/app/...) of root/tool packages.
#     HMA hides them from PackageManager; this closes the file-path side that
#     banking apps and native anti-tamper scanners enumerate directly.
for pkg in \
  com.rifsxd.ksunext \
  org.frknkrc44.hma_oss \
  org.lsposed.manager \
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
