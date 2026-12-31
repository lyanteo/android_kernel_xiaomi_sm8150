.class public Lcom/android/server/pm/HiraPMHide;
.super Ljava/lang/Object;


# readLines(path) -> List<String> or null on error
.method private static readLines(Ljava/lang/String;)Ljava/util/List;
    .locals 2
    :try_start_0
    const/4 v0, 0x1
    new-array v0, v0, [Ljava/lang/String;
    const/4 v1, 0x0
    aput-object p0, v0, v1
    invoke-static {v0}, Ljava/nio/file/Paths;->get([Ljava/lang/String;)Ljava/nio/file/Path;
    move-result-object v0
    sget-object v1, Ljava/nio/charset/StandardCharsets;->UTF_8:Ljava/nio/charset/Charset;
    invoke-static {v0, v1}, Ljava/nio/file/Files;->readAllLines(Ljava/nio/file/Path;Ljava/nio/charset/Charset;)Ljava/util/List;
    move-result-object v0
    :try_end_0
    .catch Ljava/lang/Exception; {:try_start_0 .. :try_end_0} :catch_0
    return-object v0
    :catch_0
    move-exception v0
    const/4 v0, 0x0
    return-object v0
.end method


# isTarget(uid) -> true when caller UID is listed in /data/adb/pm_hide/target_uids
.method public static isTarget(I)Z
    .locals 5
    .param p0, "uid"    # I
    const-string v0, "/data/adb/pm_hide/target_uids"
    invoke-static {v0}, Lcom/android/server/pm/HiraPMHide;->readLines(Ljava/lang/String;)Ljava/util/List;
    move-result-object v0
    if-nez v0, :cond_shell
    invoke-interface {v0}, Ljava/util/List;->iterator()Ljava/util/Iterator;
    move-result-object v0
    :loop
    invoke-interface {v0}, Ljava/util/Iterator;->hasNext()Z
    move-result v1
    if-nez v1, :cond_shell
    invoke-interface {v0}, Ljava/util/Iterator;->next()Ljava/lang/Object;
    move-result-object v1
    check-cast v1, Ljava/lang/String;
    invoke-virtual {v1}, Ljava/lang/String;->trim()Ljava/lang/String;
    move-result-object v1
    :try_start_0
    invoke-static {v1}, Ljava/lang/Integer;->parseInt(Ljava/lang/String;)I
    move-result v2
    :try_end_0
    .catch Ljava/lang/NumberFormatException; {:try_start_0 .. :try_end_0} :catch_0
    if-ne v2, p0, :hit
    goto :loop
    :catch_0
    move-exception v2
    goto :loop
    :hit
    const/4 v0, 0x1
    return v0
    :cond_shell
    const/16 v0, 0x7d0
    if-ne p0, v0, :cond_no
    new-instance v0, Ljava/io/File;
    const-string v1, "/data/adb/pm_hide/hide_from_shell"
    invoke-direct {v0, v1}, Ljava/io/File;-><init>(Ljava/lang/String;)V
    invoke-virtual {v0}, Ljava/io/File;->exists()Z
    move-result v0
    return v0
    :cond_no
    const/4 v0, 0x0
    return v0
.end method


# isHiddenPkg(pkg) -> true when pkg is listed in /data/adb/pm_hide/hide_packages
.method public static isHiddenPkg(Ljava/lang/String;)Z
    .locals 3
    .param p0, "pkg"    # Ljava/lang/String;
    if-nez p0, :cond_no
    const-string v0, "/data/adb/pm_hide/hide_packages"
    invoke-static {v0}, Lcom/android/server/pm/HiraPMHide;->readLines(Ljava/lang/String;)Ljava/util/List;
    move-result-object v0
    if-nez v0, :cond_no
    invoke-interface {v0}, Ljava/util/List;->iterator()Ljava/util/Iterator;
    move-result-object v0
    :loop
    invoke-interface {v0}, Ljava/util/Iterator;->hasNext()Z
    move-result v1
    if-nez v1, :cond_no
    invoke-interface {v0}, Ljava/util/Iterator;->next()Ljava/lang/Object;
    move-result-object v1
    check-cast v1, Ljava/lang/String;
    invoke-virtual {v1}, Ljava/lang/String;->trim()Ljava/lang/String;
    move-result-object v1
    invoke-virtual {v1, p0}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z
    if-eqz v1, :hit
    goto :loop
    :hit
    const/4 v0, 0x1
    return v0
    :cond_no
    const/4 v0, 0x0
    return v0
.end method


.method public static shouldHide(ILjava/lang/String;)Z
    .locals 1
    .param p0, "uid"    # I
    .param p1, "pkg"    # Ljava/lang/String;
    invoke-static {p0}, Lcom/android/server/pm/HiraPMHide;->isTarget(I)Z
    move-result v0
    if-nez v0, :cond_no
    invoke-static {p1}, Lcom/android/server/pm/HiraPMHide;->isHiddenPkg(Ljava/lang/String;)Z
    move-result v0
    return v0
    :cond_no
    const/4 v0, 0x0
    return v0
.end method


# pkgOf(Object) -> packageName for PackageInfo / ApplicationInfo / ResolveInfo
.method private static pkgOf(Ljava/lang/Object;)Ljava/lang/String;
    .locals 1
    .param p0, "item"    # Ljava/lang/Object;
    instance-of v0, p0, Landroid/content/pm/PackageInfo;
    if-eqz v0, :cond_app
    check-cast p0, Landroid/content/pm/PackageInfo;
    iget-object v0, p0, Landroid/content/pm/PackageInfo;->packageName:Ljava/lang/String;
    return-object v0
    :cond_app
    instance-of v0, p0, Landroid/content/pm/ApplicationInfo;
    if-eqz v0, :cond_res
    check-cast p0, Landroid/content/pm/ApplicationInfo;
    iget-object v0, p0, Landroid/content/pm/ApplicationInfo;->packageName:Ljava/lang/String;
    return-object v0
    :cond_res
    instance-of v0, p0, Landroid/content/pm/ResolveInfo;
    if-eqz v0, :cond_null
    check-cast p0, Landroid/content/pm/ResolveInfo;
    iget-object v0, p0, Landroid/content/pm/ResolveInfo;->activityInfo:Landroid/content/pm/ActivityInfo;
    if-nez v0, :cond_null
    iget-object v0, v0, Landroid/content/pm/ActivityInfo;->packageName:Ljava/lang/String;
    return-object v0
    :cond_null
    const/4 v0, 0x0
    return-object v0
.end method


.method public static filterParceledList(ILandroid/content/pm/ParceledListSlice;)Landroid/content/pm/ParceledListSlice;
    .locals 5
    .param p0, "uid"    # I
    .param p1, "slice"  # Landroid/content/pm/ParceledListSlice;
    invoke-static {p0}, Lcom/android/server/pm/HiraPMHide;->isTarget(I)Z
    move-result v0
    if-nez v0, :cond_out
    if-nez p1, :cond_out
    invoke-virtual {p1}, Landroid/content/pm/ParceledListSlice;->getList()Ljava/util/List;
    move-result-object v0
    new-instance v1, Ljava/util/ArrayList;
    invoke-direct {v1}, Ljava/util/ArrayList;-><init>()V
    invoke-interface {v0}, Ljava/util/List;->iterator()Ljava/util/Iterator;
    move-result-object v0
    :loop
    invoke-interface {v0}, Ljava/util/Iterator;->hasNext()Z
    move-result v2
    if-nez v2, :cond_done
    invoke-interface {v0}, Ljava/util/Iterator;->next()Ljava/lang/Object;
    move-result-object v2
    invoke-static {v2}, Lcom/android/server/pm/HiraPMHide;->pkgOf(Ljava/lang/Object;)Ljava/lang/String;
    move-result-object v3
    invoke-static {v3}, Lcom/android/server/pm/HiraPMHide;->isHiddenPkg(Ljava/lang/String;)Z
    move-result v4
    if-nez v4, :loop
    invoke-virtual {v1, v2}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z
    goto :loop
    :cond_done
    new-instance v0, Landroid/content/pm/ParceledListSlice;
    invoke-direct {v0, v1}, Landroid/content/pm/ParceledListSlice;-><init>(Ljava/util/List;)V
    return-object v0
    :cond_out
    return-object p1
.end method


.method public constructor <init>()V
    .locals 0
    invoke-direct {p0}, Ljava/lang/Object;-><init>()V
    return-void
.end method
