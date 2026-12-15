# Kotabit Core V1 · ESP32-C3 Super Mini

Prototipe LAN untuk flash awal via USB dan update aplikasi lewat WiFi. Target 4 MB flash, dua slot OTA, Arduino ESP32 2.x via PlatformIO. Kedua environment memakai src/main.cpp yang sama. Ganti logika pengguna di src/UserProgram.h. Pastikan tick cepat dan tidak memblokir loop.

## Flash pertama di Windows PowerShell

Pasang Python dan driver USB bila perlu. Tutup monitor lain saat upload. Sesuaikan COM3 dengan hasil device list.

```powershell
git clone https://github.com/rizkyarfians/Firmware-Kotabit.git
cd Firmware-Kotabit
python -m pip install platformio
python -m platformio device list
python -m platformio run
python -m platformio run -e core -t upload --upload-port COM3
python -m platformio device monitor -p COM3 -b 115200
```

1. Tekan RST jika log awal terlewat. Catat nama kotabit-xxxxxxxxxxxx dan dua password acak yang berbeda. Jangan membagikan log serial.
2. Sambungkan HP ke SSID tersebut dengan password Setup AP. Jika portal tidak muncul, buka http://192.168.4.1/ secara manual. Simpan WiFi 2,4 GHz. HP kehilangan internet sementara selama setup.
3. Kembali ke WiFi rumah. Cek alamat IP di serial. Buka http://NAMA-PERANGKAT.local/api/status atau gunakan IP. mDNS mengiklankan _http._tcp. Router harus mengizinkan komunikasi antarperangkat.
4. Buka alamat yang sama tanpa /api/status. Masuk dengan user kotabit dan password OTA. Upload .pio/build/servo/firmware.bin. Tunggu restart dan cek program berubah menjadi jemuran. Lanjutkan upload .pio/build/core/firmware.bin untuk menguji OTA kedua.
5. Jika SSID atau password salah, tahan BOOT (GPIO9) selama 5 detik saat board sudah menyala lalu lepaskan. Reset hanya menghapus konfigurasi WiFi. Jika router mati, firmware mencoba tersambung kembali dan program tetap berjalan.

## Kontrak LAN

- GET /api/status mengembalikan device, program, ip tanpa autentikasi.
- POST /api/ota menerima satu bagian multipart/form-data bernama firmware dengan HTTP Basic. Contoh PowerShell berikut meminta password secara interaktif.

```powershell
curl.exe -u kotabit -F "firmware=@.pio/build/servo/firmware.bin" http://192.168.1.42/api/ota
```

Ganti IP sesuai board. HTTP 200 berarti image diterima untuk restart. Verifikasi boot melalui status. Gunakan hanya firmware aplikasi hasil build proyek ini. Jangan upload bootloader, tabel partisi, atau merged image.

## Uji meja

- Uji servo MG90S tanpa beban mekanis. Sinyal GPIO3, catu servo eksternal 5 V sesuai spesifikasi unit, GND bersama. Sensor water level merah memakai VCC 3,3 V, GND bersama, S ke GPIO0. Lepas mekanisme saat uji pertama karena posisi awal 0° (masuk).
- Build servo menjalankan jemuran otomatis. Setiap 300 ms firmware merata-ratakan 16 sampel ADC 12 bit. Nilai ≥400 menarik jemuran masuk (0°), ≤150 mengeluarkan (90°), 151–399 mempertahankan target terakhir. Servo bergerak 1° per 15 ms pada 50 Hz, rentang pulsa 1000–2000 µs untuk 0–180°. Pantau ADC dan sudut lewat serial 115200. Sensor terlepas dapat menghasilkan nilai acak.
- Coba POST tanpa kredensial (harapkan 401) dan file teks dengan kredensial (400). Pastikan program sebelumnya masih aktif.
- Uji restart, putus dan sambungkan router, dua kali OTA, serta reset WiFi. Pastikan nama dan password OTA tetap sama.

## Batas prototipe

Gunakan LAN uji tepercaya saja. HTTP Basic tidak mengenkripsi password atau firmware. Jangan membuka port ke internet. Belum ada verifikasi tanda tangan image atau rollback otomatis untuk aplikasi yang gagal boot. Siapkan USB untuk recovery. Siapa pun dengan akses serial dapat membaca password. Distribusi kredensial untuk pembeli belum dirancang.

Halaman lokal hanya untuk uji OTA. Editor Blockly, compiler cloud, pencarian dari aplikasi, dan akses lintas origin website belum diimplementasikan. Artefak CI hanya untuk OTA setelah flash awal.
