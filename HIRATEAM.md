# Kernel 5.4 HiraTeam untuk POCO X3 Pro (vayu)

Asal: DUCKS-QCM-5-4/android_kernel_xiaomi_sm8150, cabang MI_SM8150_5.4, commit d2af98cbe4db.
Ditambah agar ROM MIUI Android 10 bisa memakai kernel 5.4. Masih percobaan.

## Merakit
Actions > Rakit kernel 5.4 vayu > Run workflow. Hasil ada di bagian Artifacts:
Image.gz, dtb.gz, vayu-sm8150-overlay.dtbo. Hasil ini belum berupa ZIP siap flash.

## Yang ditambah
- KernelSU-Next v3.4.0-legacy, kait langsung di source (bukan kprobes). Aplikasinya harus v3.4.0 (33294)
- sdcardfs untuk memori internal Android 10
- node baterai, charger, top_app, dan wakelocks yang dicari MIUI
- perintah WiFi Aware lama, supaya Android tidak mengulang tanpa henti
- RAM dan L3 bisa turun kecepatannya saat santai
- pengaman: kalau Android belum menyala dalam 240 detik, HP masuk recovery

## Penting
Pengaman dilepas saat ROM menulis angka 1 ke /proc/hira_nyala setelah menyala.
ROM yang tidak melakukannya akan masuk recovery setelah 4 menit, meskipun sudah menyala normal.

Konfigurasi tambahan: arch/arm64/configs/vendor/xiaomi/hira-vayu.config
