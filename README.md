# Kotabit Studio · Jemuran otomatis

ESP32-C3 Super Mini 4 MB menjalankan titik akses lokal, Blockly dan pengendali MG90S. HP hanya perlu browser. Tidak perlu WiFi rumah, akun, compiler cloud atau internet saat bermain.

## Jalankan

Untuk upgrade dari Kotabit Core dengan dua slot OTA default, unggah firmware.bin dari halaman OTA yang lama. Alternatif USB dari PowerShell di folder proyek (ubah COM7 bila perlu):

```powershell
git pull --ff-only origin main
python -m pip install platformio
python -m platformio run -t upload --upload-port COM7
python -m platformio device monitor -p COM7 -b 115200
```

Tutup Serial Monitor lain sebelum upload. Tidak perlu erase. Untuk build pertama komputer perlu internet. tools/embed.py mengambil Blockly 12.3.1 dari npm dan memeriksa SHA-256. Arsip disimpan dalam .pio/kotabit. File HTML, Blockly, terjemahan dan lisensi dikompresi ke dalam firmware. Tidak ada upload filesystem terpisah.

1. Hubungkan HP ke SSID kotabit-xxxxxxxxxxxx. Password uji **kotabit1**. Lupakan profil lama jika password sebelumnya tersimpan. Pilih tetap terhubung tanpa internet.
2. Jika portal tidak muncul atau browser portal membatasi skrip, buka **http://192.168.4.1/** di Chrome atau Safari.
3. Ketuk angka untuk mengubah ambang ADC dan sudut. Geser slider atau ubah angka pada blok kecepatan. Blok Mulai memeriksa aturan aktif setiap 300 ms. Urutan tampilan disimpan. Kondisi basah dan kering saling eksklusif, jadi menukar urutannya tidak membalik arah gerakan.
4. Untuk menghilangkan aturan, pilih blok lalu Hapus blok. Tombol tambah muncul untuk blok yang dihapus. Sambungkan semua blok ke Mulai, dengan satu blok kecepatan dan minimal satu aturan sensor.
5. Tekan **Simpan & jalankan** untuk menyimpan di NVS dan menerapkan tanpa restart. Atur ulang hanya memulihkan draf awal sampai disimpan. Matikan dan hidupkan untuk memeriksa persistensi.

## Perangkat

- Sensor water level merah ke GPIO0, VCC 3,3 V. ADC 12 bit, rata-rata 16 sampel. Default ≥400 masuk 0°, ≤150 keluar 90°, 151–399 tahan target.
- Sinyal MG90S ke GPIO3. Catu servo eksternal 5 V sesuai spesifikasi unit dan GND bersama. Mulai tanpa beban dan batasi sudut sesuai mekanisme. Saat boot posisi perintah awal mengikuti sudut masuk. Pulsa 1000–2000 µs, 50 Hz.
- Kecepatan perintah 10–180°/detik, bawaan 67°/detik. Grafik dan sudut menunjukkan perintah. Gerakan aktual dipengaruhi beban dan interval loop.
- Program tetap berjalan saat HP putus. Saat boot firmware selalu membuka AP. Kredensial WiFi rumah lama diabaikan. BOOT tidak diperlukan untuk pairing.

## API dan batas MVP

GET /api/status untuk telemetri. POST /api/program menerima form URL-encoded dengan header X-Kotabit bernilai studio. Field wet, dry, inside, outside, speed dan rules. Dua bit terbawah rules menyalakan aturan basah dan kering. Nilai rules >> 2 menyimpan urutan wds, wsd, dws, dsw, swd atau sdw (w basah, d kering, s kecepatan). Program berupa parameter tervalidasi untuk jemuran. Belum ada eksekusi kode bebas, variabel atau loop bersarang.

Halaman /ota memakai user kotabit dan password OTA acak dari serial. Gunakan hanya image aplikasi yang tepercaya. HTTP lokal tanpa TLS dan tanpa rollback otomatis. Semua klien AP dapat mengganti program jemuran, penyimpanan terakhir berlaku. Gunakan hanya untuk uji terkontrol. Untuk password AP per unit, hapus flag -DKOTABIT_TEST_AP dan build ulang. Jangan sebarkan log serial.

## Pengujian

```sh
g++ -std=c++11 -Itests -Isrc tests/motion.cpp -o /tmp/motion && /tmp/motion
python tools/embed.py
python -m pip install playwright
python -m playwright install chromium
python tests/studio.py
```

Uji browser memakai respons API simulasi. Verifikasi pada hardware mencakup portal, OTA berulang, pembacaan basah/kering, sudut, dan persistensi setelah daya diputus.

Blockly © Google LLC dan kontributor. Lisensi Apache 2.0 tersedia di web/Blockly-LICENSE.txt dan /license.
