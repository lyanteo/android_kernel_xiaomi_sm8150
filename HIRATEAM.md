# Kernel 5.4 HiraTeam untuk POCO X3 Pro (vayu)

Asal: DUCKS-QCM-5-4/android_kernel_xiaomi_sm8150, cabang MI_SM8150_5.4, commit d2af98cbe4db.
Ditambah agar ROM MIUI Android 10 bisa memakai kernel 5.4. Masih percobaan.

## Merakit
Actions > Rakit kernel 5.4 vayu > Run workflow. Hasil ada di bagian Artifacts:
Hira54-SUSFS-vayu.zip (AnyKernel3, siap flash), susfs4ksu.zip (modul KSU),
Image.gz, dtb.gz, vayu-sm8150-overlay.dtbo, config, dan APK KernelSU-Next v3.4.0.

## Yang ditambah
- KernelSU-Next v3.4.0-legacy, kait langsung di source (bukan kprobes). Aplikasinya harus v3.4.0 (33294)
- SUSFS v1.5.5 untuk sembunyikan path, mount, kstat, maps, uname, dan cmdline dari app non-root.
  Pasang susfs4ksu.zip lewat modul KernelSU-Next setelah flash kernel. Aturan ada di
  susfs4ksu/post-fs-data.sh. CONFIG_KSU_SUSFS_SUS_SU sengaja mati (tidak cocok dengan kait manual).
- sdcardfs untuk memori internal Android 10
- node baterai, charger, top_app, dan wakelocks yang dicari MIUI
- perintah WiFi Aware lama, supaya Android tidak mengulang tanpa henti
- RAM dan L3 bisa turun kecepatannya saat santai
- schedtune untuk Android 10: aplikasi di layar dapat prioritas lewat uclamp dan WALT
- zram memakai lz4, dibaca seperlunya saja
- pengaman untuk tes, bawaannya mati (lihat bawah)

## Pengaman tes
Bawaannya mati. Tambahkan `hira_guard=240` ke cmdline boot untuk menyalakannya: kalau dalam 240 detik
tidak ada yang menulis 1 ke /proc/hira_nyala, HP masuk recovery.

Konfigurasi tambahan: arch/arm64/configs/vendor/xiaomi/hira-vayu.config
