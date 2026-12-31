#!/usr/bin/env python3
import sys

path = sys.argv[1]
with open(path, "r", encoding="utf-8") as f:
    src = f.read()

H = "Lcom/android/server/pm/HiraPMHide;"

def patch(name, old, new):
    global src
    count = src.count(old)
    if count != 1:
        raise SystemExit(f"FAIL {name}: expected 1 match, got {count}")
    src = src.replace(old, new, 1)
    print(f"OK {name}")

# 1. getInstalledApplications(II): filter returned ParceledListSlice (callingUid in v0, slice in v1)
patch("getInstalledApplications",
"""    invoke-direct {v1, v2}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V

    .line 8886
    return-object v1
.end method""",
"""    invoke-direct {v1, v2}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V

    invoke-static {v0, v1}, """ + H + """->filterParceledList(ILandroid/content/pm/ParceledListSlice;)Landroid/content/pm/ParceledListSlice;

    move-result-object v1

    return-object v1
.end method""")

# 2. getInstalledPackages(II): filter final slice (callingUid in v6, slice in v3)
patch("getInstalledPackages",
"""    new-instance v3, Landroid/content/pm/ParceledListSlice;

    invoke-direct {v3, v2}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V

    monitor-exit v1

    return-object v3""",
"""    new-instance v3, Landroid/content/pm/ParceledListSlice;

    invoke-direct {v3, v2}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V

    monitor-exit v1

    invoke-static {v6, v3}, """ + H + """->filterParceledList(ILandroid/content/pm/ParceledListSlice;)Landroid/content/pm/ParceledListSlice;

    move-result-object v3

    return-object v3""")

# 3. getPackageInfo: return null for hidden package when called by target UID
patch("getPackageInfo",
"""    .line 4307
    invoke-static {}, Landroid/os/Binder;->getCallingUid()I

    move-result v5

    .line 4306
    const-wide/16 v2, -0x1""",
"""    .line 4307
    invoke-static {}, Landroid/os/Binder;->getCallingUid()I

    move-result v5

    invoke-static {v5, p1}, """ + H + """->shouldHide(ILjava/lang/String;)Z

    move-result v0

    if-nez v0, :cond_hira_ok

    const/4 v0, 0x0

    return-object v0

    :cond_hira_ok
    .line 4306
    const-wide/16 v2, -0x1""")

# 4. getApplicationInfo: return null for hidden package when called by target UID
patch("getApplicationInfo",
"""    .line 4801
    invoke-static {}, Landroid/os/Binder;->getCallingUid()I

    move-result v0

    invoke-direct {p0, p1, p2, v0, p3}, Lcom/android/server/pm/PackageManagerService;->getApplicationInfoInternal(Ljava/lang/String;III)Landroid/content/pm/ApplicationInfo;""",
"""    .line 4801
    invoke-static {}, Landroid/os/Binder;->getCallingUid()I

    move-result v0

    invoke-static {v0, p1}, """ + H + """->shouldHide(ILjava/lang/String;)Z

    move-result v0

    if-nez v0, :cond_hira_ok

    const/4 v0, 0x0

    return-object v0

    :cond_hira_ok
    invoke-static {}, Landroid/os/Binder;->getCallingUid()I

    move-result v0

    invoke-direct {p0, p1, p2, v0, p3}, Lcom/android/server/pm/PackageManagerService;->getApplicationInfoInternal(Ljava/lang/String;III)Landroid/content/pm/ApplicationInfo;""")

# 5. queryIntentActivities (ParceledListSlice in v8, callingUid fetched into v0 via Binder)
patch("queryIntentActivities",
"""    invoke-direct/range {v0 .. v6}, Lcom/android/server/pm/PackageManagerService;->queryIntentServicesInternal(Landroid/content/Intent;Ljava/lang/String;IIIZ)Ljava/util/List;

    move-result-object v0

    invoke-direct {v8, v0}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V

    return-object v8""",
"""    invoke-direct/range {v0 .. v6}, Lcom/android/server/pm/PackageManagerService;->queryIntentServicesInternal(Landroid/content/Intent;Ljava/lang/String;IIIZ)Ljava/util/List;

    move-result-object v0

    invoke-direct {v8, v0}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V

    invoke-static {}, Landroid/os/Binder;->getCallingUid()I

    move-result v0

    invoke-static {v0, v8}, """ + H + """->filterParceledList(ILandroid/content/pm/ParceledListSlice;)Landroid/content/pm/ParceledListSlice;

    move-result-object v8

    return-object v8""")

with open(path, "w", encoding="utf-8") as f:
    f.write(src)
print("PATCHED", path)
